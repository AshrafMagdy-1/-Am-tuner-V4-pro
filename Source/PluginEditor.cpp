#include "PluginEditor.h"
#include "Maqamat.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
const juce::Colour kBgObsidian   (0xff06080e);
const juce::Colour kHeaderBg     (0xff0b101a);
const juce::Colour kGlassTop     (0xff141d2c);
const juce::Colour kGlassBot     (0xff0b111b);
const juce::Colour kGlassBorder  (0xff233148);
const juce::Colour kScopeTop     (0xff0b172b);
const juce::Colour kScopeBot     (0xff050911);

const juce::Colour kNeonCyan     (0xff00e5ff);
const juce::Colour kElectricBlue (0xff2979ff);
const juce::Colour kAmberGold    (0xffffb300);
const juce::Colour kEmerald      (0xff00e676);
const juce::Colour kCrimson      (0xffff3d57);

const juce::Colour kDarkCtrl     (0xff0f1622);
const juce::Colour kTextMain     (0xfff0f6fc);
const juce::Colour kTextMuted    (0xff7e90aa);
} // namespace

AMTunerLookAndFeel::AMTunerLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, kBgObsidian);
    setColour(juce::ComboBox::backgroundColourId, kDarkCtrl);
    setColour(juce::ComboBox::textColourId, kTextMain);
    setColour(juce::ComboBox::outlineColourId, kGlassBorder);
    setColour(juce::PopupMenu::backgroundColourId, kHeaderBg);
    setColour(juce::PopupMenu::textColourId, kTextMain);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kElectricBlue);
    setColour(juce::Slider::textBoxTextColourId, kNeonCyan);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff090e16));
    setColour(juce::Slider::textBoxOutlineColourId, kGlassBorder);
    setColour(juce::Label::textColourId, kTextMuted);
}

void AMTunerLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider&) {
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.5f - 6.0f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Precision outer radial ticks
    for (int i = 0; i <= 12; ++i) {
        const float norm = static_cast<float>(i) / 12.0f;
        const float ta = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const float r1 = radius + 2.0f;
        const float r2 = radius + 5.0f;
        g.setColour(norm <= sliderPos ? kNeonCyan.withAlpha(0.85f) : kGlassBorder);
        g.drawLine(cx + std::cos(ta) * r1, cy + std::sin(ta) * r1,
                   cx + std::cos(ta) * r2, cy + std::sin(ta) * r2, 1.2f);
    }

    // Track groove
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff162032));
    g.strokePath(bgArc, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Dual-layer glowing active arc
    if (sliderPos > 0.001f) {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(kNeonCyan.withAlpha(0.24f));
        g.strokePath(valArc, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kNeonCyan);
        g.strokePath(valArc, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Brushed metallic obsidian cap
    const float innerR = radius - 7.5f;
    juce::ColourGradient capGrad(juce::Colour(0xff202d42), cx, cy - innerR,
                                 juce::Colour(0xff0a1019), cx, cy + innerR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(kGlassBorder.brighter(0.15f));
    g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    // Warm gold pointer indicator
    juce::Path p;
    const float pLen = innerR * 0.80f;
    p.addRoundedRectangle(-1.4f, -pLen, 2.8f, pLen * 0.52f, 1.4f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(kAmberGold);
    g.fillPath(p);
}

void AMTunerLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                                          bool isHover, bool) {
    auto b = btn.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = btn.getToggleState();
    const bool isBypass = btn.getButtonText().equalsIgnoreCase("BYPASS");
    const juce::Colour activeCol = isBypass ? kCrimson : kNeonCyan;

    g.setColour(on ? activeCol.withAlpha(0.24f) : (isHover ? juce::Colour(0xff19253a) : kDarkCtrl));
    g.fillRoundedRectangle(b, b.getHeight() * 0.35f);
    g.setColour(on ? activeCol : kGlassBorder);
    g.drawRoundedRectangle(b, b.getHeight() * 0.35f, on ? 1.5f : 1.0f);

    g.setColour(on ? kTextMain : kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText(btn.getButtonText(), b, juce::Justification::centred);
}

// ============================================================================
// PitchScopeComponent
// ============================================================================
void PitchScopeComponent::setTelemetry(float inHz, float tgtHz, float dCents, float inPk, float outPk, bool voiced,
                                       const std::array<float, 64>& trace, int traceHead) {
    inputHz = inHz;
    targetHz = tgtHz;
    deltaCents = dCents;
    inPeak = juce::jlimit(0.0f, 1.0f, inPk);
    outPeak = juce::jlimit(0.0f, 1.0f, outPk);
    isVoiced = voiced;
    pitchTrace = trace;
    traceHeadPos = traceHead;
    repaint();
}

juce::String PitchScopeComponent::freqToNoteLabel(float hz) {
    if (hz <= 10.0f) return "--";
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double midi = 69.0 + 12.0 * std::log2(static_cast<double>(hz) / 440.0);
    const double qSteps = std::round(midi * 2.0);
    const int semi = static_cast<int>(std::floor(qSteps / 2.0));
    const bool isQuarter = (static_cast<int>(std::abs(qSteps)) % 2) == 1;
    const int pc = ((semi % 12) + 12) % 12;
    const int oct = (semi / 12) - 1;
    return juce::String(names[pc]) + (isQuarter ? "+" : "") + juce::String(oct);
}

void PitchScopeComponent::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    juce::ColourGradient grad(kScopeTop, b.getCentreX(), b.getY(),
                              kScopeBot, b.getCentreX(), b.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(b, 12.0f);
    g.setColour(kGlassBorder);
    g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 1.2f);

    // Subtle holographic cyber grid
    g.setColour(kNeonCyan.withAlpha(0.06f));
    for (int i = 1; i < 4; ++i) {
        const float y = b.getY() + (b.getHeight() * static_cast<float>(i)) / 4.0f;
        g.drawHorizontalLine(static_cast<int>(y), b.getX() + 14.0f, b.getRight() - 14.0f);
    }
    g.setColour(kEmerald.withAlpha(0.20f));
    g.drawVerticalLine(static_cast<int>(b.getCentreX()), b.getY() + 10.0f, b.getBottom() - 48.0f);

    // Live scrolling pitch deviation trace
    auto scopeRect = b.reduced(164.0f, 18.0f).withTrimmedBottom(32.0f);
    if (scopeRect.getWidth() > 40.0f) {
        juce::Path tracePath;
        bool started = false;
        for (int i = 0; i < 64; ++i) {
            const int idx = (traceHeadPos + 1 + i) % 64;
            const float c = juce::jlimit(-100.0f, 100.0f, pitchTrace[static_cast<size_t>(idx)]);
            const float px = scopeRect.getX() + (static_cast<float>(i) / 63.0f) * scopeRect.getWidth();
            const float py = scopeRect.getCentreY() - (c / 100.0f) * (scopeRect.getHeight() * 0.42f);
            if (!started) { tracePath.startNewSubPath(px, py); started = true; }
            else tracePath.lineTo(px, py);
        }
        g.setColour(kNeonCyan.withAlpha(0.22f));
        g.strokePath(tracePath, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kNeonCyan.withAlpha(0.90f));
        g.strokePath(tracePath, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Curved -100..+100 pitch arc
    const float leftX  = b.getX() + 62.0f;
    const float rightX = b.getRight() - 62.0f;
    const float midX   = b.getCentreX();
    const float edgeY  = b.getY() + 26.0f;
    const float midY   = b.getY() + 66.0f;

    juce::Path curve;
    curve.startNewSubPath(leftX, edgeY);
    curve.quadraticTo(midX, midY, rightX, edgeY);
    g.setColour(kElectricBlue.withAlpha(0.45f));
    g.strokePath(curve, juce::PathStrokeType(2.2f));

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(kTextMuted);
    g.drawText("-100", static_cast<int>(leftX - 18), static_cast<int>(edgeY + 12), 36, 14, juce::Justification::centred);
    g.drawText("-50",  static_cast<int>(leftX + (midX - leftX) * 0.5f - 18), static_cast<int>(edgeY + 32), 36, 14, juce::Justification::centred);
    g.drawText("0",    static_cast<int>(midX - 15), static_cast<int>(midY + 6), 30, 14, juce::Justification::centred);
    g.drawText("+50",  static_cast<int>(midX + (rightX - midX) * 0.5f - 18), static_cast<int>(edgeY + 32), 36, 14, juce::Justification::centred);
    g.drawText("+100", static_cast<int>(rightX - 18), static_cast<int>(edgeY + 12), 36, 14, juce::Justification::centred);

    // Glowing pitch lock indicator
    const float clamped = juce::jlimit(-100.0f, 100.0f, deltaCents);
    const float t = (clamped + 100.0f) / 200.0f;
    const float indX = leftX + t * (rightX - leftX);
    const float curveY = (1.0f - t) * (1.0f - t) * edgeY + 2.0f * (1.0f - t) * t * ((edgeY + midY) * 0.5f) + t * t * edgeY;
    const bool locked = isVoiced && std::abs(clamped) < 10.0f;
    const juce::Colour indCol = locked ? kEmerald : kNeonCyan;

    g.setColour(indCol.withAlpha(isVoiced ? 0.34f : 0.12f));
    g.fillEllipse(indX - 12.0f, curveY - 12.0f, 24.0f, 24.0f);
    g.setColour(indCol.withAlpha(isVoiced ? 1.0f : 0.45f));
    g.fillRoundedRectangle(indX - 2.5f, curveY - 19.0f, 5.0f, 38.0f, 2.5f);

    // Bottom readouts
    const int botY = static_cast<int>(b.getBottom()) - 48;
    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawText("INPUT",  static_cast<int>(b.getX() + 18), botY, 90, 14, juce::Justification::left);
    g.drawText("TARGET", static_cast<int>(b.getRight() - 270), botY, 90, 14, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(18.5f, juce::Font::bold)));
    g.setColour(kTextMain);
    g.drawText(isVoiced ? freqToNoteLabel(inputHz) : "--",
               static_cast<int>(b.getX() + 18), botY + 13, 110, 24, juce::Justification::left);
    g.setColour(kNeonCyan);
    g.drawText(isVoiced ? freqToNoteLabel(targetHz) : "--",
               static_cast<int>(b.getRight() - 270), botY + 13, 110, 24, juce::Justification::left);

    g.setColour(kAmberGold);
    g.setFont(juce::Font(juce::FontOptions(13.5f, juce::Font::bold)));
    const juce::String cStr = isVoiced
        ? ((deltaCents >= 0 ? "+" : "") + juce::String(static_cast<int>(std::round(deltaCents))) + " c")
        : "0 c";
    g.drawText(cStr, static_cast<int>(midX - 50), botY + 4, 100, 18, juce::Justification::centred);
    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText(isVoiced ? juce::String(inputHz, 1) + " Hz" : "-- Hz",
               static_cast<int>(midX - 50), botY + 22, 100, 16, juce::Justification::centred);

    // 16-segment LED IN/OUT meters
    auto drawLedMeter = [&](int yPos, float lvl, const juce::String& lbl, juce::Colour col) {
        const float xStart = b.getRight() - 166.0f;
        g.setColour(kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
        g.drawText(lbl, static_cast<int>(xStart), yPos - 2, 24, 12, juce::Justification::right);

        const float norm = juce::jlimit(0.0f, 1.0f, std::sqrt(lvl));
        const int segs = 16;
        const float segW = 6.0f;
        const float gap = 2.0f;
        for (int s = 0; s < segs; ++s) {
            const float thresh = static_cast<float>(s + 1) / static_cast<float>(segs);
            const bool lit = norm >= thresh * 0.85f;
            const juce::Colour sc = (s >= 14) ? kCrimson : (s >= 11 ? kAmberGold : col);
            g.setColour(lit ? sc : juce::Colour(0xff141d2b));
            g.fillRoundedRectangle(xStart + 30.0f + static_cast<float>(s) * (segW + gap),
                                   static_cast<float>(yPos), segW, 6.0f, 1.5f);
        }
    };
    drawLedMeter(botY + 12, inPeak,  "IN",  kNeonCyan);
    drawLedMeter(botY + 28, outPeak, "OUT", kEmerald);
}

// ============================================================================
// KeyboardStripComponent
// ============================================================================
void KeyboardStripComponent::updateScale(amtuner::AMTunerDSP& dsp, int rootIndex, bool halfFlat) {
    activeSemis.fill(false);
    quarterSemis.fill(false);
    const int rootQ = rootIndex * 2 - (halfFlat ? 1 : 0);
    for (int cell = 0; cell < 24; ++cell) {
        if (dsp.getCellState(cell) == amtuner::CELL_SCALE) {
            const int q = ((rootQ + cell) % 24 + 24) % 24;
            const int semi = q / 2;
            activeSemis[static_cast<size_t>(semi)] = true;
            if ((q % 2) == 1) quarterSemis[static_cast<size_t>(semi)] = true;
        }
    }
    repaint();
}

void KeyboardStripComponent::paint(juce::Graphics& g) {
    static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const bool isBlack[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff080d16));
    g.fillRoundedRectangle(b, 6.0f);

    const float w = b.getWidth() / 12.0f;
    for (int i = 0; i < 12; ++i) {
        auto cell = juce::Rectangle<float>(b.getX() + i * w, b.getY(), w, b.getHeight()).reduced(1.5f, 2.5f);
        const bool active = activeSemis[static_cast<size_t>(i)];
        const bool qTone  = quarterSemis[static_cast<size_t>(i)];

        if (active) {
            g.setColour(kElectricBlue.withAlpha(0.40f));
            g.fillRoundedRectangle(cell, 4.0f);
            g.setColour(kNeonCyan);
            g.drawRoundedRectangle(cell, 4.0f, 1.3f);
        } else {
            g.setColour(isBlack[i] ? juce::Colour(0xff0c121e) : juce::Colour(0xff151f30));
            g.fillRoundedRectangle(cell, 4.0f);
            g.setColour(kGlassBorder);
            g.drawRoundedRectangle(cell, 4.0f, 0.8f);
        }

        g.setColour(active ? kTextMain : kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(noteNames[i], cell.withTrimmedBottom(qTone ? 11.0f : 0.0f), juce::Justification::centred);
        if (qTone) {
            g.setColour(kNeonCyan);
            g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
            g.drawText("1/2", cell.withTop(cell.getCentreY() + 2.0f), juce::Justification::centred);
        }
    }
}

// ============================================================================
// CentsGridComponent
// ============================================================================
CentsGridComponent::CentsGridComponent(amtuner::AMTunerDSP& dspRef) : dsp(dspRef) {}

int CentsGridComponent::hitTestCell(juce::Point<int> pos, int& outRow) const {
    auto b = getLocalBounds().toFloat().reduced(10.0f, 6.0f);
    b.removeFromTop(18.0f);
    const float labelW = 54.0f;
    auto grid = b.withTrimmedLeft(labelW);
    if (!grid.contains(pos.toFloat())) return -1;

    const float rowH = grid.getHeight() / 2.0f;
    outRow = (pos.y - grid.getY()) < rowH ? 0 : 1;
    const int col = static_cast<int>((pos.x - grid.getX()) / (grid.getWidth() / 24.0f));
    return juce::jlimit(0, 23, col);
}

void CentsGridComponent::mouseDown(const juce::MouseEvent& e) {
    int row = -1;
    const int col = hitTestCell(e.getPosition(), row);
    if (col < 0) return;

    const uint8_t cur = dsp.getCellState(col);
    if (row == 0) {
        dsp.setCellState(col, cur == amtuner::CELL_BYPASS ? amtuner::CELL_OFF : amtuner::CELL_BYPASS);
    } else {
        if (e.mods.isRightButtonDown()) {
            const int next = (dsp.getCentOffset(col) + 5 > 45) ? -45 : (dsp.getCentOffset(col) + 5);
            dsp.setCentOffset(col, static_cast<int8_t>(next));
        } else {
            dsp.setCellState(col, cur == amtuner::CELL_SCALE ? amtuner::CELL_OFF : amtuner::CELL_SCALE);
        }
    }
    repaint();
}

void CentsGridComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
    int row = -1;
    const int col = hitTestCell(e.getPosition(), row);
    if (col >= 0 && row == 1 && dsp.getCellState(col) == amtuner::CELL_SCALE) {
        const int delta = wheel.deltaY > 0.0f ? 2 : -2;
        dsp.setCentOffset(col, static_cast<int8_t>(dsp.getCentOffset(col) + delta));
        repaint();
    }
}

void CentsGridComponent::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    juce::ColourGradient grad(kGlassTop, b.getCentreX(), b.getY(),
                              kGlassBot, b.getCentreX(), b.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(kGlassBorder);
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.0f);

    auto inner = b.reduced(10.0f, 6.0f);
    auto hdr = inner.removeFromTop(18.0f);
    const float labelW = 54.0f;
    auto hdrGrid = hdr.withTrimmedLeft(labelW);
    const float colW = hdrGrid.getWidth() / 24.0f;

    g.setColour(kNeonCyan);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText("CENTS", hdr.withWidth(labelW), juce::Justification::centredLeft);

    for (int i = 0; i < 24; ++i) {
        auto hc = juce::Rectangle<float>(hdrGrid.getX() + i * colW, hdrGrid.getY(), colW, hdrGrid.getHeight());
        g.setColour((i % 2 == 0) ? kTextMuted : kTextMuted.withAlpha(0.55f));
        g.setFont(juce::Font(juce::FontOptions(9.5f)));
        g.drawText((i % 2 == 0) ? juce::String((i / 2) * 100) : "1/2", hc, juce::Justification::centred);
    }

    const float rowH = inner.getHeight() / 2.0f;
    auto row0 = inner.removeFromTop(rowH);
    auto row1 = inner;

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText("Bypass", row0.withWidth(labelW), juce::Justification::centredLeft);
    g.drawText("Scale",  row1.withWidth(labelW), juce::Justification::centredLeft);

    auto grid0 = row0.withTrimmedLeft(labelW);
    auto grid1 = row1.withTrimmedLeft(labelW);

    for (int i = 0; i < 24; ++i) {
        const uint8_t st = dsp.getCellState(i);
        const int off = dsp.getCentOffset(i);

        auto c0 = juce::Rectangle<float>(grid0.getX() + i * colW, grid0.getY(), colW, grid0.getHeight()).reduced(1.5f, 2.5f);
        const bool isBy = (st == amtuner::CELL_BYPASS);
        g.setColour(isBy ? kCrimson.withAlpha(0.45f) : kDarkCtrl);
        g.fillRoundedRectangle(c0, 3.5f);
        g.setColour(isBy ? kCrimson : kGlassBorder);
        g.drawRoundedRectangle(c0, 3.5f, 1.0f);

        auto c1 = juce::Rectangle<float>(grid1.getX() + i * colW, grid1.getY(), colW, grid1.getHeight()).reduced(1.5f, 2.5f);
        const bool isSc = (st == amtuner::CELL_SCALE);
        g.setColour(isSc ? kElectricBlue.withAlpha(0.44f) : kDarkCtrl);
        g.fillRoundedRectangle(c1, 3.5f);
        g.setColour(isSc ? kNeonCyan : kGlassBorder);
        g.drawRoundedRectangle(c1, 3.5f, isSc ? 1.3f : 1.0f);

        if (isSc && off != 0) {
            g.setColour(kAmberGold);
            g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
            g.drawText((off > 0 ? "+" : "") + juce::String(off), c1, juce::Justification::centred);
        }
    }
}

// ============================================================================
// AMTunerAudioProcessorEditor
// ============================================================================
AMTunerAudioProcessorEditor::AMTunerAudioProcessorEditor(AMTunerAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      centsGrid(p.getDSP()) {
    setLookAndFeel(&laf);
    setSize(940, 640);

    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(pitchScope);

    setupKnob(correctionKnob, correctionLbl, "CORRECTION", "%");
    setupKnob(vibratoKnob,    vibratoLbl,    "VIBRATO",    "%");
    setupKnob(retuneKnob,     retuneLbl,     "RETUNE",     " ms");

    static const char* notes[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) rootBox.addItem(notes[i], i + 1);

    const auto& maqamat = amtuner::getBuiltinMaqamat();
    auto* rootMenu = scaleBox.getRootMenu();
    std::vector<juce::String> families;
    for (const auto& m : maqamat) {
        juce::String fam(m.family);
        if (std::find(families.begin(), families.end(), fam) == families.end()) {
            families.push_back(fam);
        }
    }
    for (const auto& fam : families) {
        juce::PopupMenu sub;
        for (int i = 0; i < static_cast<int>(maqamat.size()); ++i) {
            if (fam == maqamat[static_cast<size_t>(i)].family) {
                sub.addItem(i + 1, juce::String(maqamat[static_cast<size_t>(i)].en));
            }
        }
        rootMenu->addSubMenu(fam, sub);
    }

    addAndMakeVisible(rootLbl);
    addAndMakeVisible(rootBox);
    addAndMakeVisible(halfFlatBtn);
    addAndMakeVisible(tuningLbl);
    addAndMakeVisible(tuningSlider);
    tuningSlider.setSliderStyle(juce::Slider::IncDecButtons);
    tuningSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 60, 24);
    tuningSlider.setTextValueSuffix(" Hz");

    addAndMakeVisible(scaleLbl);
    addAndMakeVisible(scaleBox);
    addAndMakeVisible(keyboardStrip);

    inputTypeBox.addItem("Soprano", 1);
    inputTypeBox.addItem("Alto-Tenor", 2);
    inputTypeBox.addItem("Low Male", 3);
    inputTypeBox.addItem("Instrument", 4);
    inputTypeBox.addItem("Bass Instrument", 5);

    addAndMakeVisible(inputTypeLbl);
    addAndMakeVisible(inputTypeBox);

    setupKnob(flexKnob,      flexLbl,      "FLEX TUNE", "%");
    setupKnob(transposeKnob, transposeLbl, "TRANSPOSE", " st");
    setupKnob(throatKnob,    throatLbl,    "THROAT",    "%");

    addAndMakeVisible(formantBtn);
    addAndMakeVisible(lowLatencyBtn);
    addAndMakeVisible(centsGrid);

    auto& apvts = audioProcessor.apvts;
    bypassAtt     = std::make_unique<BtnAtt>(apvts, "bypass",     bypassBtn);
    correctionAtt = std::make_unique<SliderAtt>(apvts, "correction", correctionKnob);
    vibratoAtt    = std::make_unique<SliderAtt>(apvts, "vibrato",    vibratoKnob);
    retuneAtt     = std::make_unique<SliderAtt>(apvts, "retune",     retuneKnob);
    rootAtt       = std::make_unique<ComboAtt>(apvts, "rootNote",   rootBox);
    halfFlatAtt   = std::make_unique<BtnAtt>(apvts, "halfFlat",   halfFlatBtn);
    tuningAtt     = std::make_unique<SliderAtt>(apvts, "tuning",     tuningSlider);
    scaleAtt      = std::make_unique<ComboAtt>(apvts, "maqam",      scaleBox);
    inputTypeAtt  = std::make_unique<ComboAtt>(apvts, "inputType",  inputTypeBox);
    flexAtt       = std::make_unique<SliderAtt>(apvts, "flexTune",   flexKnob);
    transposeAtt  = std::make_unique<SliderAtt>(apvts, "transpose",  transposeKnob);
    formantAtt    = std::make_unique<BtnAtt>(apvts, "formant",    formantBtn);
    throatAtt     = std::make_unique<SliderAtt>(apvts, "throat",     throatKnob);
    lowLatencyAtt = std::make_unique<BtnAtt>(apvts, "lowLatency", lowLatencyBtn);

    lastMaqamSeen = static_cast<int>(*apvts.getRawParameterValue("maqam"));
    startTimerHz(30);
}

AMTunerAudioProcessorEditor::~AMTunerAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void AMTunerAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Label& l,
                                            const juce::String& text, const juce::String& suffix) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    s.setTextValueSuffix(suffix);
    addAndMakeVisible(s);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    addAndMakeVisible(l);
}

void AMTunerAudioProcessorEditor::timerCallback() {
    auto& dsp = audioProcessor.getDSP();
    const auto& tel = dsp.getTelemetry();

    std::array<float, 64> traceCopy{};
    for (int i = 0; i < 64; ++i) {
        traceCopy[static_cast<size_t>(i)] = tel.pitchTrace[static_cast<size_t>(i)].load(std::memory_order_relaxed);
    }

    pitchScope.setTelemetry(
        tel.inputFreqHz.load(std::memory_order_relaxed),
        tel.targetFreqHz.load(std::memory_order_relaxed),
        tel.deltaCents.load(std::memory_order_relaxed),
        tel.inPeak.load(std::memory_order_relaxed),
        tel.outPeak.load(std::memory_order_relaxed),
        tel.isVoiced.load(std::memory_order_relaxed),
        traceCopy,
        tel.traceHead.load(std::memory_order_relaxed)
    );

    const int maqamIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("maqam"));
    if (maqamIdx != lastMaqamSeen) {
        lastMaqamSeen = maqamIdx;
        const auto& presets = amtuner::getBuiltinMaqamat();
        if (maqamIdx >= 0 && maqamIdx < static_cast<int>(presets.size())) {
            const auto& preset = presets[static_cast<size_t>(maqamIdx)];
            if (auto* pRoot = audioProcessor.apvts.getParameter("rootNote")) {
                pRoot->setValueNotifyingHost(pRoot->convertTo0to1(static_cast<float>(preset.rootIndex)));
            }
            if (auto* pHalf = audioProcessor.apvts.getParameter("halfFlat")) {
                pHalf->setValueNotifyingHost(preset.halfFlat ? 1.0f : 0.0f);
            }
        }
        centsGrid.repaint();
    }

    const int rootIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("rootNote"));
    const bool hf = *audioProcessor.apvts.getRawParameterValue("halfFlat") > 0.5f;
    keyboardStrip.updateScale(dsp, rootIdx, hf);
}

void AMTunerAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBgObsidian);

    // Subtle ambient top glow
    juce::ColourGradient glow(kElectricBlue.withAlpha(0.15f), static_cast<float>(getWidth()) * 0.5f, 0.0f,
                              kBgObsidian, static_cast<float>(getWidth()) * 0.5f, 260.0f, false);
    g.setGradientFill(glow);
    g.fillRect(getLocalBounds());

    // Header bar
    auto hdr = getLocalBounds().reduced(12, 8).removeFromTop(44).toFloat();
    g.setColour(kHeaderBg);
    g.fillRoundedRectangle(hdr, 10.0f);
    g.setColour(kGlassBorder);
    g.drawRoundedRectangle(hdr, 10.0f, 1.0f);

    // Neon LED + Title + Company
    g.setColour(kNeonCyan.withAlpha(0.35f));
    g.fillEllipse(hdr.getX() + 12.0f, hdr.getCentreY() - 7.0f, 14.0f, 14.0f);
    g.setColour(kNeonCyan);
    g.fillEllipse(hdr.getX() + 15.0f, hdr.getCentreY() - 4.0f, 8.0f, 8.0f);

    g.setColour(kTextMain);
    g.setFont(juce::Font(juce::FontOptions(16.0f, juce::Font::bold)));
    g.drawText("AM TUNER V3", static_cast<int>(hdr.getX() + 34), static_cast<int>(hdr.getY()), 145, static_cast<int>(hdr.getHeight()), juce::Justification::centredLeft);

    g.setColour(kAmberGold);
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText("Ashraf M Prd", static_cast<int>(hdr.getX() + 176), static_cast<int>(hdr.getY()), 135, static_cast<int>(hdr.getHeight()), juce::Justification::centredLeft);

    // Glassmorphic cards
    auto inner = getLocalBounds().reduced(12, 8).withTrimmedTop(54);
    inner.removeFromTop(154);
    inner.removeFromTop(10);

    auto row2 = inner.removeFromTop(156);
    auto leftCard  = row2.removeFromLeft(330).toFloat();
    row2.removeFromLeft(10);
    auto rightCard = row2.toFloat();

    auto drawGlassCard = [&](juce::Rectangle<float> r) {
        juce::ColourGradient cg(kGlassTop, r.getCentreX(), r.getY(), kGlassBot, r.getCentreX(), r.getBottom(), false);
        g.setGradientFill(cg);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(kGlassBorder);
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawHorizontalLine(static_cast<int>(r.getY() + 1.0f), r.getX() + 10.0f, r.getRight() - 10.0f);
    };

    drawGlassCard(leftCard);
    drawGlassCard(rightCard);

    inner.removeFromTop(10);
    auto row3 = inner.removeFromTop(108).toFloat();
    drawGlassCard(row3);
}

void AMTunerAudioProcessorEditor::resized() {
    auto hdr = getLocalBounds().reduced(12, 8).removeFromTop(44).reduced(10, 8);
    bypassBtn.setBounds(hdr.removeFromRight(92));

    auto inner = getLocalBounds().reduced(12, 8).withTrimmedTop(54);
    pitchScope.setBounds(inner.removeFromTop(154));
    inner.removeFromTop(10);

    auto row2 = inner.removeFromTop(156);
    auto leftCard = row2.removeFromLeft(330).reduced(10, 10);
    row2.removeFromLeft(10);
    auto rightCard = row2.reduced(12, 10);

    auto layoutKnob = [](juce::Rectangle<int> box, juce::Label& lbl, juce::Slider& s) {
        lbl.setBounds(box.removeFromTop(16));
        s.setBounds(box.reduced(2));
    };

    const int kw = leftCard.getWidth() / 3;
    layoutKnob(leftCard.removeFromLeft(kw), correctionLbl, correctionKnob);
    layoutKnob(leftCard.removeFromLeft(kw), vibratoLbl,    vibratoKnob);
    layoutKnob(leftCard,                     retuneLbl,     retuneKnob);

    auto rTop = rightCard.removeFromTop(50);
    auto rootCol = rTop.removeFromLeft(145);
    rootLbl.setBounds(rootCol.removeFromTop(16));
    rootBox.setBounds(rootCol.removeFromLeft(84).reduced(0, 3));
    halfFlatBtn.setBounds(rootCol.reduced(4, 3));

    rTop.removeFromLeft(12);
    auto tuneCol = rTop.removeFromLeft(155);
    tuningLbl.setBounds(tuneCol.removeFromTop(16));
    tuningSlider.setBounds(tuneCol.reduced(0, 3));

    rTop.removeFromLeft(12);
    scaleLbl.setBounds(rTop.removeFromTop(16));
    scaleBox.setBounds(rTop.reduced(0, 3));

    rightCard.removeFromTop(10);
    keyboardStrip.setBounds(rightCard.removeFromTop(66));

    inner.removeFromTop(10);
    auto row3 = inner.removeFromTop(108).reduced(12, 8);
    auto inCol = row3.removeFromLeft(155);
    inCol.removeFromTop(12);
    inputTypeLbl.setBounds(inCol.removeFromTop(16));
    inputTypeBox.setBounds(inCol.removeFromTop(28));

    row3.removeFromLeft(16);
    layoutKnob(row3.removeFromLeft(105), flexLbl,      flexKnob);
    row3.removeFromLeft(12);
    layoutKnob(row3.removeFromLeft(105), transposeLbl, transposeKnob);
    row3.removeFromLeft(14);
    formantBtn.setBounds(row3.removeFromLeft(105).reduced(4, 28));
    row3.removeFromLeft(14);
    layoutKnob(row3.removeFromLeft(105), throatLbl,    throatKnob);
    row3.removeFromLeft(14);
    lowLatencyBtn.setBounds(row3.removeFromLeft(118).reduced(4, 28));

    inner.removeFromTop(10);
    centsGrid.setBounds(inner);
}

juce::AudioProcessorEditor* AMTunerAudioProcessor::createEditor() {
    return new AMTunerAudioProcessorEditor(*this);
}
