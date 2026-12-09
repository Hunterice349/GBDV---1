#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "PedalboardComponent.h"

class GBDVMaterialLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setMaterial(int skin, float phase) noexcept;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
private:
    int currentSkin = 2;
    float animationPhase = 0.0f;
};

class UniversalFXEngineAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                      private juce::Timer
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
    void refreshHardwareControls();
    static constexpr int baseWidth = 1160;
    static constexpr int baseHeight = 760;
    static constexpr std::array<int, 6> scaleValues { 50, 60, 70, 80, 90, 100 };

    UniversalFXEngineAudioProcessor& processorRef;
    GBDVPedalboardComponent pedalboard;
    GBDVMaterialLookAndFeel materialLookAndFeel;
    float animationPhase = 0.0f;
    float scaleFactor = 1.0f;
    bool modularRack = false;

    juce::Label titleLabel, modeLabel, skinLabel, scaleLabel, selectorLabel;
    juce::ComboBox modeSelector, skinSelector;
    std::array<juce::TextButton, 6> scaleButtons;
    juce::Slider selectorKnob;
    std::array<juce::Slider, 6> encoders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 6> encoderAttachments;
    std::array<juce::String, 6> mappedParameterIds {};
    std::array<juce::Label, 6> encoderLabels;
    juce::TextButton parameterPageButton { "PARAMS 1/1" };
    int lastSelectedEffect = -1;
    int parameterPage = 0;
    juce::TextButton previousButton { "< PREV" }, nextButton { "NEXT >" };
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
