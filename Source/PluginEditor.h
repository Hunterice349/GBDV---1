#pragma once

#include <JuceHeader.h>
#include <array>
#include <functional>
#include "PluginProcessor.h"
#include "PedalboardComponent.h"
#include "SkinGalleryComponent.h"
#include "AI/AIStudioComponent.h"

class GBDVKnobSlider final : public juce::Slider
{
public:
    std::function<void(GBDVKnobSlider&)> onContextMenu;

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
        {
            if (onContextMenu)
                onContextMenu(*this);
            return;
        }
        juce::Slider::mouseDown(event);
    }
};

class GBDVScaleContextListener final : public juce::MouseListener
{
public:
    std::function<void(const juce::MouseEvent&)> onPopup;

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu() && onPopup)
            onPopup(event);
    }
};

class GBDVMaterialLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setMaterial(int skin, float phase) noexcept;
    void setAccentOverride(juce::Colour colour) noexcept { accentOverride = colour; }
    void setUiScale(float scale) noexcept { uiScale = juce::jlimit(0.5f, 1.0f, scale); }
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
private:
    juce::Colour currentAccent() const noexcept;
    int currentSkin = 2;
    float animationPhase = 0.0f;
    float uiScale = 1.0f;
    juce::Colour accentOverride { 0x00000000 };
};

class UniversalFXEngineAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                      private juce::Timer
{
public:
    explicit UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor&);
    ~UniversalFXEngineAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void setAIStudioMode(bool shouldShow);

private:
    void timerCallback() override;
    void applySkin();
    void applyUiScale();
    void refreshHardwareControls();
    void refreshPowerState();
    void showKnobStyleMenu(GBDVKnobSlider& knob);
    void showScaleContextMenu(const juce::MouseEvent& event);
    void applyKnobStyle(GBDVKnobSlider& knob, int styleIndex);
    void applyKnobStyleToAll(int styleIndex);
    void chooseCustomSkinPhoto();
    int getKnobStyleIndex(const GBDVKnobSlider& knob) const noexcept;
    static constexpr int baseWidth = 1160;
    static constexpr int baseHeight = 900;
    static constexpr std::array<int, 6> scaleValues { 50, 60, 70, 80, 90, 100 };

    UniversalFXEngineAudioProcessor& processorRef;
    GBDVPedalboardComponent pedalboard;
    GBDVAIStudioComponent aiStudio;
    bool aiStudioMode = false;
    GBDVMaterialLookAndFeel materialLookAndFeel;
    GBDVScaleContextListener scaleContextListener;
    float animationPhase = 0.0f;
    float scaleFactor = 1.0f;
    bool modularRack = false;

    juce::Label titleLabel, modeLabel, skinLabel, artworkLabel, scaleLabel,
                chainLabel, categoryLabel, screenLabel;
    juce::ComboBox modeSelector, skinSelector, artworkSelector;
    juce::TextButton skinGalleryButton { "SKINS" }, importSkinButton { "LOAD PHOTO" };
    juce::TextButton aiStudioButton { "AI STUDIO" };
    std::unique_ptr<juce::FileChooser> skinFileChooser;
    juce::Image customSkinImage;
    std::unique_ptr<SkinGalleryComponent> skinGallery;
    std::array<juce::TextButton, 6> scaleButtons;
    GBDVKnobSlider categoryKnob, chainKnob, screenKnob;
    juce::TextButton addFxButton { "ADD FX" }, removeFxButton { "DELETE" };
    juce::TextButton moveLeftButton { "MOVE LEFT" }, moveRightButton { "MOVE RIGHT" };
    juce::TextButton screenPreviousButton { "PAGE PREV" }, screenNextButton { "PAGE NEXT" };
    juce::TextButton masterSwitch { "SWITCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> masterPowerAttachment;
    bool lastPowerState = true;
    std::array<GBDVKnobSlider, 9> encoders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 9> encoderAttachments;
    std::array<juce::String, 9> mappedParameterIds {};
    std::array<juce::Label, 9> encoderLabels;
    std::array<juce::Slider, 10> slotMixSliders;
    std::array<juce::Label, 10> slotMixLabels;
    std::array<juce::TextButton, 10> slotFootswitches;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 10> slotMixAttachments;
    juce::TextButton parameterPageButton { "PARAMS 1/1" };
    int lastSelectedEffect = -1;
    int parameterPage = 0;
    // Navigation is handled by the two rotary selectors; no PREV/NEXT buttons.
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessorEditor)
};
