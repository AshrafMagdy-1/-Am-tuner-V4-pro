#include "PluginProcessor.h"
#include "Maqamat.h"
#include <algorithm>
#include <memory>

AMTunerAudioProcessor::AMTunerAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AMTunerAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("correction", "Correction", 0.0f, 100.0f, 80.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("vibrato",    "Vibrato",    0.0f, 100.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("retune",     "Retune",     0.0f, 200.0f, 15.0f));
    p.push_back(std::make_unique<juce::AudioParameterInt>  ("rootNote",   "Root Note",  0, 11, 4));
    p.push_back(std::make_unique<juce::AudioParameterBool> ("halfFlat",   "Half Flat",  true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("tuning",     "Tuning Hz",  415.0f, 465.0f, 440.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("flexTune",   "Flex Tune",  0.0f, 100.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterInt>  ("transpose",  "Transpose",  -12, 12, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool> ("formant",    "Formant",    false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("throat",     "Throat",     50.0f, 150.0f, 100.0f));
    const int maxMaqam = static_cast<int>(amtuner::getBuiltinMaqamat().size()) - 1;
    p.push_back(std::make_unique<juce::AudioParameterInt>  ("maqam",      "Maqam",      0, maxMaqam, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>  ("inputType",  "Input Type", 0, 4, 1));
    p.push_back(std::make_unique<juce::AudioParameterBool> ("lowLatency", "Low Latency", false));
    p.push_back(std::make_unique<juce::AudioParameterBool> ("bypass",     "Bypass",     false));
    return { p.begin(), p.end() };
}

bool AMTunerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void AMTunerAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    dsp.prepare(sampleRate);
    const size_t cap = static_cast<size_t>(std::max(512, samplesPerBlock));
    tmpOutL.assign(cap, 0.0f);
    tmpOutR.assign(cap, 0.0f);
    lastMaqamIdx = -1;
    const bool ll = *apvts.getRawParameterValue("lowLatency") > 0.5f;
    setLatencySamples(ll ? static_cast<int>(sampleRate * 0.012) : static_cast<int>(sampleRate * 0.022));
}

void AMTunerAudioProcessor::releaseResources() {}

void AMTunerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numChannels == 0 || numSamples == 0) return;

    const int maqamIdx = static_cast<int>(*apvts.getRawParameterValue("maqam"));
    if (maqamIdx != lastMaqamIdx) {
        lastMaqamIdx = maqamIdx;
        dsp.loadMaqam(maqamIdx);
    }

    if (static_cast<int>(tmpOutL.size()) < numSamples) {
        tmpOutL.resize(static_cast<size_t>(numSamples));
        tmpOutR.resize(static_cast<size_t>(numSamples));
    }

    amtuner::AMTunerDSP::Params params;
    params.bypass = *apvts.getRawParameterValue("bypass") > 0.5f;
    params.lowLatency = *apvts.getRawParameterValue("lowLatency") > 0.5f;
    params.correctionPct = *apvts.getRawParameterValue("correction");
    params.vibratoPct = *apvts.getRawParameterValue("vibrato");
    params.retuneMs = *apvts.getRawParameterValue("retune");
    params.flexTunePct = *apvts.getRawParameterValue("flexTune");
    params.transposeSt = static_cast<int>(*apvts.getRawParameterValue("transpose"));
    params.formantOn = *apvts.getRawParameterValue("formant") > 0.5f;
    params.throatPct = *apvts.getRawParameterValue("throat");
    params.tuningHz = *apvts.getRawParameterValue("tuning");
    params.rootIndex = static_cast<int>(*apvts.getRawParameterValue("rootNote"));
    params.halfFlat = *apvts.getRawParameterValue("halfFlat") > 0.5f;
    params.inputType = static_cast<int>(*apvts.getRawParameterValue("inputType"));

    const float* inL = buffer.getReadPointer(0);
    const float* inR = (numChannels > 1) ? buffer.getReadPointer(1) : inL;

    dsp.processStereo(inL, inR, tmpOutL.data(), tmpOutR.data(), numSamples, params);

    buffer.copyFrom(0, 0, tmpOutL.data(), numSamples);
    if (numChannels > 1) {
        buffer.copyFrom(1, 0, tmpOutR.data(), numSamples);
    }
}

void AMTunerAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AMTunerAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType())) {
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new AMTunerAudioProcessor();
}
