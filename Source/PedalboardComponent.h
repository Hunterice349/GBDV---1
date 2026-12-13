#pragma once

#include <JuceHeader.h>
#include <array>
#include <complex>
#include <vector>
#include "PluginProcessor.h"

class GBDVPedalboardComponent final : public juce::Component
{
public:
    explicit GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& processor);
    ~GBDVPedalboardComponent() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void updateMeterTelemetry(float leftPeak, float rightPeak);
    void updateSpectrumTelemetry();

    int getSelectedEffectIndex() const noexcept { return selectedEffect; }
    juce::RangedAudioParameter* getSelectedParameter(int index, int page = 0) const noexcept;
    juce::String getSelectedParameterId(int index, int page = 0) const;
    juce::String getSelectedParameterName(int index, int page = 0) const;
    int getSelectedParameterCount() const;
    juce::String getSelectedEffectName() const;
    void selectNextEffect(int direction);
    void selectEffectByIndex(int index);
    void setDisplayMode(bool modularRack);
    void stepDisplayPage(int direction);
    void selectDisplayPage(int page);
    void setAccentOverride(juce::Colour colour) noexcept
    {
        accentOverride = colour;
        const auto readable = colour.withBrightness(juce::jmax(0.88f, colour.getBrightness()));
        for (auto* label : { &sectionTitle, &displayLabel, &libraryStatus, &colourLabel })
            label->setColour(juce::Label::textColourId, readable);
        for (auto* button : { &displayPreviousButton, &displayNextButton, &addButton,
                              &removeButton, &moveEarlierButton, &moveLaterButton })
        {
            button->setColour(juce::TextButton::textColourOffId, readable);
            button->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        }
        for (auto& button : footswitches)
            button.setColour(juce::TextButton::textColourOffId, readable);
        for (auto* combo : { &categorySelector, &librarySelector, &colourSelector })
            combo->setColour(juce::ComboBox::textColourId, readable);
        librarySearch.setColour(juce::TextEditor::textColourId, readable);
        repaint();
        for (auto& tile : tiles) if (tile) tile->repaint();
    }
    int getDisplayPageIndex() const noexcept { return displayPage; }
    int getLibraryNavigationCount() const noexcept;
    int getLibraryNavigationPosition() const noexcept;
    juce::String getLibraryNavigationLabel() const;
    int getLibraryNavigationEffectIndex() const noexcept;
    void selectLibraryNavigationPosition(int position);
    int getLibraryCategoryId() const noexcept;
    juce::String getLibraryCategoryName() const;
    int getLibraryEffectCount() const noexcept;
    int getLibraryEffectPosition() const noexcept;
    juce::String getLibraryEffectName() const;
    int getLibrarySelectedEffectIndex() const noexcept;
    int getChainEffectCount() const noexcept;
    int getChainEffectPosition() const noexcept;
    void selectChainEffectPosition(int position);
    void setLibraryCategoryId(int categoryId);
    void selectLibraryEffectPosition(int position);
    void addSelectedLibraryEffect();
    void removeSelectedEffectFromChain();
    void moveSelectedEffectFromHardware(int direction);
    void moveSelectedEffect(int direction);

private:
    class PatchCableOverlay;
    class PedalTile final : public juce::Component, private juce::Timer
    {
    public:
        PedalTile(GBDVPedalboardComponent& owner, int effectIndex);
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void refresh();
    private:
        void timerCallback() override;
        juce::RangedAudioParameter* getDriveParameter(int index) const noexcept;
        juce::Rectangle<float> getDriveKnobBounds(int index) const noexcept;
        juce::Rectangle<float> getDriveFootswitchBounds(int index) const noexcept;
        juce::RangedAudioParameter* getFuzzParameter(int index) const noexcept;
        juce::Rectangle<float> getFuzzKnobBounds(int index) const noexcept;
        juce::Rectangle<float> getFuzzFootswitchBounds() const noexcept;
        juce::Rectangle<float> getFuzzModelSwitchBounds() const noexcept;
        juce::Rectangle<float> getGenericKnobBounds(int index) const noexcept;
        juce::Rectangle<float> getGenericFootswitchBounds() const noexcept;
        GBDVPedalboardComponent& owner;
        int effectIndex;
        int draggedFuzzParameter=-1;
        int draggedDriveParameter=-1;
        int draggedGenericParameter=-1;
        float dragStartY=0.0f,dragStartNormalised=0.0f;
        float ledGlow = 0.0f;
    };

    void selectEffect(int effectIndex);
    void refreshTiles();
    void paintPatchCables(juce::Graphics& g);
    void rebuildLibrary();
    void updateLibraryStatus();
    void updateDisplayText();
    void setDisplayPage(int direction);
    static int effectIndexForCatalogueId(int catalogueId) noexcept;
    static juce::Colour pedalColour(int colourId) noexcept;

    UniversalFXEngineAudioProcessor& processorRef;
    juce::Label sectionTitle, displayLabel, colourLabel, libraryStatus;
    juce::TextButton displayPreviousButton { "‹" }, displayNextButton { "›" };
    juce::TextEditor librarySearch;
    juce::ComboBox categorySelector, librarySelector, colourSelector;
    juce::TextButton addButton { "ADD FX  +" }, removeButton { "REMOVE" };
    juce::TextButton moveEarlierButton { "MOVE  ←" }, moveLaterButton { "MOVE  →" };
    std::array<juce::TextButton, 10> footswitches;
    std::array<std::unique_ptr<PedalTile>, 13> tiles;
    std::unique_ptr<PatchCableOverlay> patchCableOverlay;
    int selectedEffect = 0;
    // Stable catalogue-index mapping: the rotary position is never inferred from ComboBox internals.
    std::vector<int> libraryEffectIds;
    int selectedLibraryEffectPosition = -1;
    struct LibraryNavigationItem { bool isCategory = false; int catalogueId = 0; juce::String label; };
    std::vector<LibraryNavigationItem> libraryNavigation;
    int selectedLibraryNavigationPosition = -1;
    juce::Rectangle<int> cabinetBounds;
    juce::Rectangle<int> oledBounds;
    juce::Rectangle<float> libraryActionBounds;
    int displayPage = 0; // Keep the pedalboard visible; stereo VU telemetry is live on the home page and full VU page.
    float displayPeakLeft = 0.0f;
    float displayPeakRight = 0.0f;
    static constexpr int spectrumFftSize = 2048;
    std::array<float, spectrumFftSize> spectrumInput {};
    std::array<std::complex<float>, spectrumFftSize> spectrumFftData {};
    std::array<float, 32> spectrumBands {};
    bool modularRack = false;
    juce::Colour accentOverride { 0x00000000 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GBDVPedalboardComponent)
};
