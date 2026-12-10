#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "PedalboardComponent.h"
#include "SkinGalleryComponent.h"

class GBDVMaterialLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setMaterial(int skin, float phase) noexcept;
    void setKnobStyle(int style) noexcept { currentKnobStyle = juce::jlimit(0, 13, style); }
    void setUiScale(float scale) noexcept { uiScale = juce::jlimit(0.5f, 1.0f, scale); }
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
private:
    int currentSkin = 2;
    int currentKnobStyle = 0;
    float animationPhase = 0.0f;
    float uiScale = 1.0f;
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
    void refreshPowerState();
    static constexpr int baseWidth = 1160;
    static constexpr int baseHeight = 760;
    static constexpr std::array<int, 6> scaleValues { 50, 60, 70, 80, 90, 100 };

    UniversalFXEngineAudioProcessor& processorRef;
    GBDVPedalboardComponent pedalboard;
    GBDVMaterialLookAndFeel materialLookAndFeel;
    float animationPhase = 0.0f;
    float scaleFactor = 1.0f;
    bool modularRack = false;

    juce::Label titleLabel, modeLabel, skinLabel, artworkLabel, scaleLabel, selectorLabel, categoryLabel;
    juce::Label knobStyleLabel;
    juce::ComboBox modeSelector, skinSelector, artworkSelector, knobStyleSelector;
    juce::TextButton skinGalleryButton { "SKIN GALLERY" };
    std::unique_ptr<SkinGalleryComponent> skinGallery;
    juce::Image customSkinImage;
    juce::File customSkinFile;
    std::unique_ptr<juce::PropertiesFile> skinGallerySettings;
    std::array<juce::TextButton, 6> scaleButtons;
    juce::Slider selectorKnob, categoryKnob;
    juce::TextButton addFxButton { "ADD FX" }, removeFxButton { "REMOVE" };
    juce::TextButton moveLeftButton { "MOVE LEFT" }, moveRightButton { "MOVE RIGHT" };
    juce::TextButton masterSwitch { "SWITCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> masterPowerAttachment;
    bool lastPowerState = true;
    std::array<juce::Slider, 6> encoders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 6> encoderAttachments;
    std::array<juce::String, 6> mappedParameterIds {};
    std::array<juce::Label, 6> encoderLabels;
    juce::TextButton parameterPageButton { "PARAMS 1/1" };
    int lastSelectedEffect = -1;
    int parameterPage = 0;
    // Navigation is handled by the two rotary selectors; no PREV/NEXT buttons.
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
