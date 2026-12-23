#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class AMTunerLookAndFeel : public juce::LookAndFeel_V4 {
public:
    AMTunerLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class PitchScopeComponent : public juce::Component {
public:
    void setTelemetry(float inHz, float targetHz, float deltaCents, float inPk, float outPk, bool voiced,
                      const std::array<float, 64>& trace, int traceHead);
    void paint(juce::Graphics&) override;

private:
    float inputHz = 0.0f, targetHz = 0.0f, deltaCents = 0.0f;
    float inPeak = 0.0f, outPeak = 0.0f;
    bool isVoiced = false;
    std::array<float, 64> pitchTrace{};
    int traceHeadPos = 0;
    static juce::String freqToNoteLabel(float hz);
};

class KeyboardStripComponent : public juce::Component {
public:
    void updateScale(amtuner::AMTunerDSP& dsp, int rootIndex, bool halfFlat);
    void paint(juce::Graphics&) override;

private:
    std::array<bool, 12> activeSemis{};
    std::array<bool, 12> quarterSemis{};
};

class CentsGridComponent : public juce::Component {
public:
    explicit CentsGridComponent(amtuner::AMTunerDSP& dspRef);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    amtuner::AMTunerDSP& dsp;
    int hitTestCell(juce::Point<int> pos, int& outRow) const;
};

class AMTunerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer {
public:
    explicit AMTunerAudioProcessorEditor(AMTunerAudioProcessor&);
    ~AMTunerAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, const juce::String& suffix);

    AMTunerAudioProcessor& audioProcessor;
    AMTunerLookAndFeel laf;

    juce::ToggleButton bypassBtn{ "BYPASS" };
    PitchScopeComponent pitchScope;

    juce::Slider correctionKnob, vibratoKnob, retuneKnob;
    juce::Label correctionLbl, vibratoLbl, retuneLbl;

    juce::Label rootLbl{ {}, "ROOT NOTE" }, tuningLbl{ {}, "A4 TUNING" }, scaleLbl{ {}, "MAQAM / BRANCH" };
    juce::ComboBox rootBox, scaleBox;
    juce::ToggleButton halfFlatBtn{ "1/2 b" };
    juce::Slider tuningSlider;
    KeyboardStripComponent keyboardStrip;

    juce::Label inputTypeLbl{ {}, "VOICE PROFILE" };
    juce::ComboBox inputTypeBox;
    juce::Slider flexKnob, transposeKnob, throatKnob;
    juce::Label flexLbl, transposeLbl, throatLbl;
    juce::ToggleButton formantBtn{ "FORMANT" }, lowLatencyBtn{ "LOW LATENCY" };

    CentsGridComponent centsGrid;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt    = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<BtnAtt> bypassAtt, halfFlatAtt, formantAtt, lowLatencyAtt;
    std::unique_ptr<SliderAtt> correctionAtt, vibratoAtt, retuneAtt, tuningAtt, flexAtt, transposeAtt, throatAtt;
    std::unique_ptr<ComboAtt> rootAtt, scaleAtt, inputTypeAtt;

    int lastMaqamSeen = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AMTunerAudioProcessorEditor)
};
