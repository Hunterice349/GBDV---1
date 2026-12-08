#pragma once

#include <JuceHeader.h>
#include <array>

#include "PluginProcessor.h"
#include "PedalboardComponent.h"

class GBDVMaterialLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setMaterial(int skin, float phase) noexcept;
    void drawRotarySlider(
        juce::Graphics& graphics,
        int x,
        int y,
        int width,
        int height,
        float sliderPosition,
        float rotaryStartAngle,
        float rotaryEndAngle,
        juce::Slider& slider) override;

private:
    int currentSkin = 2;
    float animationPhase = 0.0f;
};

class UniversalFXEngineAudioProcessorEditor final
    : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor&);
    ~UniversalFXEngineAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applySkin();
    void applyUiScale();

    static constexpr int baseWidth = 1360;
    static constexpr int baseHeight = 980;
    static constexpr std::array<int, 6> scaleValues { 50, 60, 70, 80, 90, 100 };

    UniversalFXEngineAudioProcessor& processorRef;
    GBDVPedalboardComponent pedalboard;
    GBDVMaterialLookAndFeel materialLookAndFeel;
    float animationPhase = 0.0f;
    float scaleFactor = 1.0f;

    juce::Label titleLabel;
    juce::Label overdriveHeader;
    juce::Label fuzzHeader;
    juce::Label chorusHeader;
    juce::Label skinLabel;
    juce::Label scaleLabel;
    juce::ComboBox skinSelector;
    std::array<juce::TextButton, 6> scaleButtons;

    juce::Label driveLabel, toneLabel, levelLabel, mixLabel;
    juce::Label fuzzDriveLabel, fuzzToneLabel, fuzzLevelLabel, fuzzMixLabel;
    juce::Label chorusRateLabel, chorusDepthLabel, chorusMixLabel;
    juce::Label chorusFeedbackLabel, chorusToneLabel, chorusWidthLabel;

    juce::Slider driveSlider, toneSlider, levelSlider, mixSlider;
    juce::Slider fuzzDriveSlider, fuzzToneSlider, fuzzLevelSlider, fuzzMixSlider;
    juce::Slider chorusRateSlider, chorusDepthSlider, chorusMixSlider;
    juce::Slider chorusFeedbackSlider, chorusToneSlider, chorusWidthSlider;

    juce::ToggleButton enabledButton { "OVERDRIVE ON" };
    juce::ToggleButton fuzzEnabledButton { "FUZZ ON" };
    juce::ToggleButton chorusEnabledButton { "CHORUS ON" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> driveAttachment, toneAttachment, levelAttachment, mixAttachment;
    std::unique_ptr<SliderAttachment> fuzzDriveAttachment, fuzzToneAttachment, fuzzLevelAttachment, fuzzMixAttachment;
    std::unique_ptr<SliderAttachment> chorusRateAttachment, chorusDepthAttachment, chorusMixAttachment;
    std::unique_ptr<SliderAttachment> chorusFeedbackAttachment, chorusToneAttachment, chorusWidthAttachment;
    std::unique_ptr<ButtonAttachment> enabledAttachment, fuzzEnabledAttachment, chorusEnabledAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
