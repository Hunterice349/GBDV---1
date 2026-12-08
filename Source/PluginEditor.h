#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "PedalboardComponent.h"

class GBDVMaterialLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setMaterial(int skin, float phase) noexcept;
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
    std::array<juce::Slider, 4> encoders;
    std::array<juce::Label, 4> encoderLabels;
    std::array<juce::RangedAudioParameter*, 4> mappedParameters {};
    juce::TextButton previousButton { "< PREV" }, nextButton { "NEXT >" };
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
