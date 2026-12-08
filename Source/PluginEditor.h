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
    juce::Label statusLabel;
    juce::Label driveLabel;
    juce::Label toneLabel;
    juce::Label levelLabel;
    juce::Label mixLabel;

    juce::Slider driveSlider;
    juce::Slider toneSlider;
    juce::Slider levelSlider;
    juce::Slider mixSlider;
    juce::ToggleButton enabledButton { "OVERDRIVE" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> toneAttachment;
    std::unique_ptr<SliderAttachment> levelAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<ButtonAttachment> enabledAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
