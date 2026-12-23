#pragma once
#include "Maqamat.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace amtuner {

static constexpr double kTwoPi = 6.28318530717958647692;

struct InputPreset {
    double fMin;
    double fMax;
    int wInt;
};

inline InputPreset getInputPreset(int idx) {
    switch (idx) {
        case 0: return { 190.0, 1100.0, 640 };  // Soprano
        case 2: return { 55.0,  420.0,  1152 }; // Low Male
        case 3: return { 80.0,  1400.0, 960 };  // Instrument
        case 4: return { 35.0,  380.0,  1280 }; // Bass Instrument
        case 1:
        default: return { 90.0, 780.0,  960 };  // Alto-Tenor
    }
}

// Lightweight stereo biquad filter for Formant / Throat shaping
struct BiquadTilt {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1L = 0.0, z2L = 0.0, z1R = 0.0, z2R = 0.0;

    void reset() { z1L = z2L = z1R = z2R = 0.0; }

    void setHighShelf(double sampleRate, double freqHz, double gainDb, double slopeQ = 0.707) {
        if (sampleRate <= 0.0) return;
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * std::min(sampleRate * 0.42, std::max(80.0, freqHz)) / sampleRate;
        const double cw = std::cos(w0);
        const double sw = std::sin(w0);
        const double alpha = sw / (2.0 * slopeQ);
        const double sqA = std::sqrt(A);

        const double a0 = (A + 1.0) - (A - 1.0) * cw + 2.0 * sqA * alpha;
        const double inv = 1.0 / std::max(1e-9, a0);
        b0 = (A * ((A + 1.0) + (A - 1.0) * cw + 2.0 * sqA * alpha)) * inv;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cw)) * inv;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cw - 2.0 * sqA * alpha)) * inv;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cw)) * inv;
        a2 = ((A + 1.0) - (A - 1.0) * cw - 2.0 * sqA * alpha) * inv;
    }

    inline float processL(float x) {
        const double y = b0 * x + z1L;
        z1L = b1 * x - a1 * y + z2L;
        z2L = b2 * x - a2 * y;
        return static_cast<float>(y);
    }

    inline float processR(float x) {
        const double y = b0 * x + z1R;
        z1R = b1 * x - a1 * y + z2R;
        z2R = b2 * x - a2 * y;
        return static_cast<float>(y);
    }
};

// Band-limited, 2x-decimated YIN pitch tracker with octave-jump guard
class YinPitchTracker {
public:
    static constexpr int RING_SIZE = 16384;
    static constexpr int RING_MASK = RING_SIZE - 1;
    static constexpr int MAX_W_BUF = 2048;

    void prepare(double sr) {
        sampleRate = sr > 0.0 ? sr : 48000.0;
        detSampleRate = sampleRate * 0.5;
        winBuf.assign(MAX_W_BUF, 0.0f);
        cmndf.assign(1024, 1.0f);
        hpState = 0.0f;
        hpPrevIn = 0.0f;
        lpState = 0.0f;
        lastValidFreq = 0.0;
        isVoiced = false;
        inputType = -1;
        setInputType(1);
    }

    void setInputType(int typeIdx) {
        if (typeIdx == inputType && tauMax > 0) return;
        inputType = typeIdx;
        const auto p = getInputPreset(typeIdx);
        tauMin = std::max(4, static_cast<int>(std::floor(detSampleRate / p.fMax)));
        tauMax = std::min(440, static_cast<int>(std::ceil(detSampleRate / p.fMin)));
        wInt = std::min(480, std::min(p.wInt / 2, MAX_W_BUF - tauMax - 2));
        wBuf = wInt + tauMax;
    }

    int getTauMax() const { return tauMax * 2; }

    inline float filterForDetection(float x) {
        // High-pass ~60Hz to remove rumble/DC + low-pass to tame sibilance
        const float hp = 0.985f * (hpState + x - hpPrevIn);
        hpPrevIn = x;
        hpState = hp;
        lpState += 0.28f * (hp - lpState);
        return lpState;
    }

    bool detect(const std::vector<float>& detRing, int writePtr, double& outFreqHz) {
        const int startIdx = (writePtr - wBuf * 2) & RING_MASK;
        double sumSq = 0.0;
        for (int i = 0; i < wBuf; ++i) {
            const int idx0 = (startIdx + i * 2) & RING_MASK;
            const int idx1 = (idx0 + 1) & RING_MASK;
            const float s = 0.5f * (detRing[static_cast<size_t>(idx0)] + detRing[static_cast<size_t>(idx1)]);
            winBuf[static_cast<size_t>(i)] = s;
            if (i < wInt) sumSq += static_cast<double>(s) * s;
        }

        const double rms = std::sqrt(sumSq / static_cast<double>(std::max(1, wInt)));
        const double dbfs = 20.0 * std::log10(rms + 1e-12);
        if (dbfs < -50.0) {
            isVoiced = false;
            lastValidFreq = 0.0;
            return false;
        }

        cmndf[0] = 1.0f;
        float runningSum = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau) {
            float diff = 0.0f;
            for (int j = 0; j < wInt; ++j) {
                const float d = winBuf[static_cast<size_t>(j)] - winBuf[static_cast<size_t>(j + tau)];
                diff += d * d;
            }
            runningSum += diff;
            cmndf[static_cast<size_t>(tau)] = (runningSum < 1e-9f)
                ? 1.0f
                : ((diff * static_cast<float>(tau)) / runningSum);
        }

        int tauStar = -1;
        for (int tau = tauMin; tau <= tauMax; ++tau) {
            if (cmndf[static_cast<size_t>(tau)] < 0.16f) {
                while (tau + 1 <= tauMax && cmndf[static_cast<size_t>(tau + 1)] < cmndf[static_cast<size_t>(tau)]) {
                    ++tau;
                }
                tauStar = tau;
                break;
            }
        }
        if (tauStar < 0) {
            float minVal = 1e9f;
            for (int tau = tauMin; tau <= tauMax; ++tau) {
                const float v = cmndf[static_cast<size_t>(tau)];
                if (v < minVal) { minVal = v; tauStar = tau; }
            }
        }

        if (tauStar < tauMin) {
            isVoiced = false;
            return false;
        }

        const float conf = std::max(0.0f, std::min(1.0f, 1.0f - cmndf[static_cast<size_t>(tauStar)]));
        if (isVoiced) {
            if (conf < 0.50f) { isVoiced = false; lastValidFreq = 0.0; return false; }
        } else {
            if (conf < 0.72f) return false;
            isVoiced = true;
        }

        double tauHat = static_cast<double>(tauStar);
        if (tauStar > tauMin && tauStar < tauMax) {
            const double s0 = cmndf[static_cast<size_t>(tauStar - 1)];
            const double s1 = cmndf[static_cast<size_t>(tauStar)];
            const double s2 = cmndf[static_cast<size_t>(tauStar + 1)];
            const double denom = s0 - 2.0 * s1 + s2;
            if (std::abs(denom) > 1e-12) {
                const double d = std::max(-0.5, std::min(0.5, (s0 - s2) / (2.0 * denom)));
                tauHat = static_cast<double>(tauStar) + d;
            }
        }

        double candidate = detSampleRate / std::max(1.0, tauHat);

        // Octave-jump guard
        if (lastValidFreq > 20.0 && conf < 0.90f) {
            const double ratio = candidate / lastValidFreq;
            if (ratio > 1.85 && ratio < 2.15) candidate *= 0.5;
            else if (ratio > 0.46 && ratio < 0.54) candidate *= 2.0;
        }

        lastValidFreq = candidate;
        outFreqHz = candidate;
        return true;
    }

private:
    double sampleRate = 48000.0;
    double detSampleRate = 24000.0;
    int inputType = -1;
    int tauMin = 20, tauMax = 300, wInt = 480, wBuf = 780;
    bool isVoiced = false;
    float hpState = 0.0f, hpPrevIn = 0.0f, lpState = 0.0f;
    double lastValidFreq = 0.0;
    std::vector<float> winBuf, cmndf;
};

// High-quality stereo-linked pitch correction engine (zero clicks, zero dropouts)
class AMTunerDSP {
public:
    static constexpr int RING_SIZE = YinPitchTracker::RING_SIZE;
    static constexpr int RING_MASK = YinPitchTracker::RING_MASK;

    void prepare(double sr) {
        sampleRate = sr > 0.0 ? sr : 48000.0;
        ringL.assign(RING_SIZE, 0.0f);
        ringR.assign(RING_SIZE, 0.0f);
        detRing.assign(RING_SIZE, 0.0f);
        writePtr = 0;
        hopCounter = 0;
        detector.prepare(sampleRate);
        throatShelf.reset();

        currentT0 = sampleRate / 220.0;
        smoothT0 = currentT0;
        winSamples = sampleRate * 0.030;
        phaseA = 0.0;
        rTarget = 1.0;
        rSmooth = 1.0;
        wetGain = 0.0;
        lfoPhase = 0.0;
        voiced = false;
        wasVoiced = false;
        freqHist.fill(0.0);
        freqHistIdx = 0;
        lastThroatGainDb = 0.0;
        throatShelf.setHighShelf(sampleRate, 1400.0, 0.0, 0.707);

        cellStates.fill(CELL_OFF);
        centOffsets.fill(0);
        for (int idx : getBuiltinMaqamat()[0].intervals) {
            if (idx >= 0 && idx < 24) cellStates[static_cast<size_t>(idx)] = CELL_SCALE;
        }
    }

    void loadMaqam(int maqamIndex) {
        const auto& list = getBuiltinMaqamat();
        if (maqamIndex < 0 || maqamIndex >= static_cast<int>(list.size())) return;
        cellStates.fill(CELL_OFF);
        for (int idx : list[static_cast<size_t>(maqamIndex)].intervals) {
            if (idx >= 0 && idx < 24) cellStates[static_cast<size_t>(idx)] = CELL_SCALE;
        }
    }

    void setCellState(int idx, uint8_t state) {
        if (idx >= 0 && idx < 24) cellStates[static_cast<size_t>(idx)] = state;
    }

    uint8_t getCellState(int idx) const {
        return (idx >= 0 && idx < 24) ? cellStates[static_cast<size_t>(idx)] : CELL_OFF;
    }

    void setCentOffset(int idx, int8_t cents) {
        if (idx >= 0 && idx < 24) {
            centOffsets[static_cast<size_t>(idx)] = static_cast<int8_t>(std::max(-49, std::min(49, static_cast<int>(cents))));
        }
    }

    int8_t getCentOffset(int idx) const {
        return (idx >= 0 && idx < 24) ? centOffsets[static_cast<size_t>(idx)] : 0;
    }

    struct Telemetry {
        static constexpr int HIST_SIZE = 64;
        std::atomic<float> inputFreqHz{ 0.0f };
        std::atomic<float> targetFreqHz{ 0.0f };
        std::atomic<float> deltaCents{ 0.0f };
        std::atomic<float> inPeak{ 0.0f };
        std::atomic<float> outPeak{ 0.0f };
        std::atomic<bool> isVoiced{ false };
        std::array<std::atomic<float>, HIST_SIZE> pitchTrace{};
        std::atomic<int> traceHead{ 0 };
    };

    const Telemetry& getTelemetry() const { return telemetry; }

    struct Params {
        bool bypass = false;
        bool lowLatency = false;
        float correctionPct = 80.0f;
        float vibratoPct = 0.0f;
        float retuneMs = 12.0f;
        float flexTunePct = 0.0f;
        int transposeSt = 0;
        bool formantOn = false;
        float throatPct = 100.0f;
        float tuningHz = 440.0f;
        int rootIndex = 4;
        bool halfFlat = true;
        int inputType = 1;
    };

    void processStereo(const float* inL, const float* inR,
                       float* outL, float* outR,
                       int numSamples, const Params& p) {
        detector.setInputType(p.inputType);
        const int hopSize = p.lowLatency ? 256 : 512;

        // Fixed optimal window per voice profile keeps phaseA and phaseB strictly 180 deg apart
        // so wA + wB == 1.0 always and delay wraps occur strictly when weight == 0.0 (zero clicks!)
        double winSec = 0.030;
        switch (p.inputType) {
            case 0: winSec = p.lowLatency ? 0.018 : 0.024; break; // Soprano
            case 2: winSec = p.lowLatency ? 0.028 : 0.038; break; // Low Male
            case 4: winSec = p.lowLatency ? 0.032 : 0.042; break; // Bass Instrument
            default: winSec = p.lowLatency ? 0.022 : 0.030; break; // Alto-Tenor / Instrument
        }
        winSamples = std::max(256.0, sampleRate * winSec);
        const double baseDelay = 32.0;

        const double dt = 1.0 / sampleRate;
        const double alphaRetune = (p.retuneMs <= 0.5f)
            ? 1.0
            : (1.0 - std::exp(-dt / (static_cast<double>(p.retuneMs) * 0.001)));
        const double alphaFade = 1.0 - std::exp(-dt / 0.010);
        const double lfoInc = (kTwoPi * 5.5) / sampleRate;

        // Update throat / formant high-shelf filter only when changed
        const double targetTiltDb = p.formantOn ? ((static_cast<double>(p.throatPct) - 100.0) * 0.10) : 0.0;
        if (std::abs(targetTiltDb - lastThroatGainDb) > 0.05) {
            lastThroatGainDb = targetTiltDb;
            throatShelf.setHighShelf(sampleRate, 1400.0, targetTiltDb, 0.707);
        }

        float blockInPeak = 0.0f;
        float blockOutPeak = 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            const float xL = inL[i];
            const float xR = inR[i];
            const float mid = 0.5f * (xL + xR);

            ringL[static_cast<size_t>(writePtr)] = xL;
            ringR[static_cast<size_t>(writePtr)] = xR;
            detRing[static_cast<size_t>(writePtr)] = detector.filterForDetection(mid);

            blockInPeak = std::max(blockInPeak, std::max(std::abs(xL), std::abs(xR)));

            if (++hopCounter >= hopSize) {
                hopCounter = 0;
                double rawFreqHz = 0.0;
                voiced = detector.detect(detRing, writePtr, rawFreqHz);
                telemetry.isVoiced.store(voiced, std::memory_order_relaxed);

                if (voiced && rawFreqHz > 0.0) {
                    if (!wasVoiced) {
                        // Reset median history on fresh note onset to prevent stale pitch glide
                        freqHist.fill(rawFreqHz);
                        freqHistIdx = 0;
                        smoothT0 = sampleRate / std::max(25.0, rawFreqHz);
                        wasVoiced = true;
                    }
                    // 3-frame median filter eliminates single-frame pitch glitches
                    freqHist[static_cast<size_t>(freqHistIdx)] = rawFreqHz;
                    freqHistIdx = (freqHistIdx + 1) % 3;
                    const double a = freqHist[0], b = freqHist[1], c = freqHist[2];
                    double freqHz = std::max(std::min(a, b), std::min(std::max(a, b), c));
                    if (freqHz <= 0.0) freqHz = rawFreqHz;

                    currentT0 = sampleRate / std::max(25.0, freqHz);
                    smoothT0 += 0.35 * (currentT0 - smoothT0);

                    const double inCents = freqToCents(freqHz, p.tuningHz);
                    const auto snap = findNearestScaleTarget(inCents, p.rootIndex, p.halfFlat, cellStates, centOffsets);

                    telemetry.inputFreqHz.store(static_cast<float>(freqHz), std::memory_order_relaxed);
                    telemetry.deltaCents.store(static_cast<float>(snap.deltaCents), std::memory_order_relaxed);
                    telemetry.targetFreqHz.store(static_cast<float>(freqHz * std::pow(2.0, snap.deltaCents / 1200.0)), std::memory_order_relaxed);

                    const int h = (telemetry.traceHead.load(std::memory_order_relaxed) + 1) % Telemetry::HIST_SIZE;
                    telemetry.pitchTrace[static_cast<size_t>(h)].store(static_cast<float>(snap.deltaCents), std::memory_order_relaxed);
                    telemetry.traceHead.store(h, std::memory_order_relaxed);

                    if (snap.isBypassed) {
                        rTarget = 1.0;
                    } else {
                        const double f = std::max(0.0, std::min(1.0, static_cast<double>(p.flexTunePct) / 100.0));
                        double flexGain = 1.0;
                        if (f > 0.0) {
                            const double hi = 20.0 + 200.0 * std::pow(1.0 - f, 1.5);
                            const double lo = 0.5 * hi;
                            const double d = std::abs(snap.deltaCents);
                            if (d >= hi) flexGain = 0.0;
                            else if (d > lo) {
                                const double u = (d - lo) / (hi - lo);
                                flexGain = 1.0 - u * u * (3.0 - 2.0 * u);
                            }
                        }
                        rTarget = std::pow(2.0, (flexGain * snap.deltaCents) / 1200.0);
                    }
                } else {
                    wasVoiced = false;
                    rTarget = 1.0;
                    telemetry.inputFreqHz.store(0.0f, std::memory_order_relaxed);
                    telemetry.targetFreqHz.store(0.0f, std::memory_order_relaxed);
                    telemetry.deltaCents.store(0.0f, std::memory_order_relaxed);
                }
            }

            rSmooth += alphaRetune * (rTarget - rSmooth);
            const bool needWet = !p.bypass && (voiced || p.transposeSt != 0 || p.formantOn);
            wetGain += alphaFade * ((needWet ? 1.0 : 0.0) - wetGain);

            lfoPhase += lfoInc;
            if (lfoPhase >= kTwoPi) lfoPhase -= kTwoPi;

            const double vibCents = voiced ? (static_cast<double>(p.vibratoPct) / 100.0) * 45.0 * std::sin(lfoPhase) : 0.0;
            const double corrCents = (static_cast<double>(p.correctionPct) / 100.0) * 1200.0 * std::log2(std::max(0.25, rSmooth));
            const double totalCents = corrCents + static_cast<double>(p.transposeSt) * 100.0 + vibCents;
            const double rTotal = std::max(0.5, std::min(2.0, std::pow(2.0, totalCents / 1200.0)));

            // Dual-tap phase-locked delay-line pitch shifter
            // phaseB is ALWAYS locked at exactly 180 deg from phaseA -> wA + wB == 1.0 identically,
            // and each tap ONLY wraps when its Hann weight is strictly 0.0 (mathematically click-free).
            const double rateDiff = 1.0 - rTotal;
            phaseA += rateDiff / winSamples;
            if (phaseA >= 1.0) phaseA -= 1.0;
            else if (phaseA < 0.0) phaseA += 1.0;

            const double phaseB = (phaseA >= 0.5) ? (phaseA - 0.5) : (phaseA + 0.5);

            const double delayA = std::max(8.0, std::min(static_cast<double>(RING_SIZE - 16), baseDelay + phaseA * winSamples));
            const double delayB = std::max(8.0, std::min(static_cast<double>(RING_SIZE - 16), baseDelay + phaseB * winSamples));

            const double wA = 0.5 * (1.0 - std::cos(kTwoPi * phaseA));
            const double wB = 1.0 - wA;

            const double rIdxA = static_cast<double>(writePtr) - delayA;
            const double rIdxB = static_cast<double>(writePtr) - delayB;

            double yWetL = wA * readCubic(ringL, rIdxA) + wB * readCubic(ringL, rIdxB);
            double yWetR = wA * readCubic(ringR, rIdxA) + wB * readCubic(ringR, rIdxB);

            if (p.formantOn && std::abs(lastThroatGainDb) > 0.05) {
                yWetL = throatShelf.processL(static_cast<float>(yWetL));
                yWetR = throatShelf.processR(static_cast<float>(yWetR));
            }

            const int dryIdx = (writePtr - static_cast<int>(baseDelay)) & RING_MASK;
            const double yDryL = ringL[static_cast<size_t>(dryIdx)];
            const double yDryR = ringR[static_cast<size_t>(dryIdx)];

            float finalL = static_cast<float>(wetGain * yWetL + (1.0 - wetGain) * yDryL);
            float finalR = static_cast<float>(wetGain * yWetR + (1.0 - wetGain) * yDryR);

            if (!std::isfinite(finalL)) finalL = 0.0f;
            if (!std::isfinite(finalR)) finalR = 0.0f;

            outL[i] = finalL;
            outR[i] = finalR;

            blockOutPeak = std::max(blockOutPeak, std::max(std::abs(finalL), std::abs(finalR)));
            writePtr = (writePtr + 1) & RING_MASK;
        }

        telemetry.inPeak.store(blockInPeak, std::memory_order_relaxed);
        telemetry.outPeak.store(blockOutPeak, std::memory_order_relaxed);
    }

private:
    static inline double readCubic(const std::vector<float>& ring, double idxF) {
        const int base = static_cast<int>(std::floor(idxF));
        const double frac = idxF - static_cast<double>(base);
        const double x0 = ring[static_cast<size_t>((base - 1) & RING_MASK)];
        const double x1 = ring[static_cast<size_t>(base & RING_MASK)];
        const double x2 = ring[static_cast<size_t>((base + 1) & RING_MASK)];
        const double x3 = ring[static_cast<size_t>((base + 2) & RING_MASK)];
        const double c0 = x1;
        const double c1 = 0.5 * (x2 - x0);
        const double c2 = x0 - 2.5 * x1 + 2.0 * x2 - 0.5 * x3;
        const double c3 = 0.5 * (x3 - x0) + 1.5 * (x1 - x2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    double sampleRate = 48000.0;
    std::vector<float> ringL, ringR, detRing;
    int writePtr = 0, hopCounter = 0;
    YinPitchTracker detector;
    BiquadTilt throatShelf;
    std::array<uint8_t, 24> cellStates{};
    std::array<int8_t, 24> centOffsets{};
    bool voiced = false, wasVoiced = false;
    double currentT0 = 218.0, smoothT0 = 218.0, winSamples = 1440.0;
    double phaseA = 0.0;
    double rTarget = 1.0, rSmooth = 1.0;
    double wetGain = 0.0, lfoPhase = 0.0;
    double lastThroatGainDb = 0.0;
    std::array<double, 3> freqHist{};
    int freqHistIdx = 0;
    Telemetry telemetry;
};

} // namespace amtuner
