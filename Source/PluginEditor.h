#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class UniversalFXEngineAudioProcessorEditor final
    : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor&);
    ~UniversalFXEngineAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applySkin();

    juce::Label titleLabel;
    juce::Label overdriveHeader;
    juce::Label fuzzHeader;
    juce::Label chorusHeader;
    juce::Label skinLabel;
    juce::ComboBox skinSelector;

    juce::Label driveLabel, toneLabel, levelLabel, mixLabel;
    juce::Label fuzzDriveLabel, fuzzToneLabel, fuzzLevelLabel, fuzzMixLabel;
    juce::Label chorusRateLabel, chorusDepthLabel, chorusMixLabel;

    juce::Slider driveSlider, toneSlider, levelSlider, mixSlider;
    juce::Slider fuzzDriveSlider, fuzzToneSlider, fuzzLevelSlider, fuzzMixSlider;
    juce::Slider chorusRateSlider, chorusDepthSlider, chorusMixSlider;

    juce::ToggleButton enabledButton { "OVERDRIVE ON" };
    juce::ToggleButton fuzzEnabledButton { "FUZZ ON" };
    juce::ToggleButton chorusEnabledButton { "CHORUS ON" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> driveAttachment, toneAttachment, levelAttachment, mixAttachment;
    std::unique_ptr<SliderAttachment> fuzzDriveAttachment, fuzzToneAttachment, fuzzLevelAttachment, fuzzMixAttachment;
    std::unique_ptr<SliderAttachment> chorusRateAttachment, chorusDepthAttachment, chorusMixAttachment;
    std::unique_ptr<ButtonAttachment> enabledAttachment, fuzzEnabledAttachment, chorusEnabledAttachment;

    float animationPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
