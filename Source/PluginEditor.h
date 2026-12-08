#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class UniversalFXEngineAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor&);
    ~UniversalFXEngineAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    juce::Label titleLabel;
    juce::Label overdriveHeader;
    juce::Label fuzzHeader;

    juce::Label driveLabel;
    juce::Label toneLabel;
    juce::Label levelLabel;
    juce::Label mixLabel;

    juce::Label fuzzDriveLabel;
    juce::Label fuzzToneLabel;
    juce::Label fuzzLevelLabel;
    juce::Label fuzzMixLabel;

    juce::Slider driveSlider;
    juce::Slider toneSlider;
    juce::Slider levelSlider;
    juce::Slider mixSlider;

    juce::Slider fuzzDriveSlider;
    juce::Slider fuzzToneSlider;
    juce::Slider fuzzLevelSlider;
    juce::Slider fuzzMixSlider;

    juce::ToggleButton enabledButton { "OVERDRIVE ON" };
    juce::ToggleButton fuzzEnabledButton { "FUZZ ON" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> toneAttachment;
    std::unique_ptr<SliderAttachment> levelAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;

    std::unique_ptr<SliderAttachment> fuzzDriveAttachment;
    std::unique_ptr<SliderAttachment> fuzzToneAttachment;
    std::unique_ptr<SliderAttachment> fuzzLevelAttachment;
    std::unique_ptr<SliderAttachment> fuzzMixAttachment;

    std::unique_ptr<ButtonAttachment> enabledAttachment;
    std::unique_ptr<ButtonAttachment> fuzzEnabledAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
