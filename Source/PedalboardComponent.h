#pragma once

#include <JuceHeader.h>
#include <array>

#include "PluginProcessor.h"

class GBDVPedalboardComponent final : public juce::Component,
                                      public juce::DragAndDropContainer,
                                      private juce::DragAndDropTarget
{
public:
    explicit GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& processor);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class PedalTile final : public juce::Component
    {
    public:
        PedalTile(GBDVPedalboardComponent& owner, int effectIndex);
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void refresh();
    private:
        GBDVPedalboardComponent& owner;
        int effectIndex;
        bool dragStarted = false;
    };

    bool isInterestedInDragSource(const SourceDetails&) override;
    void itemDropped(const SourceDetails&) override;
    void selectEffect(int effectIndex);
    void refreshTiles();
    void mapUniversalControls();
    static int effectIndexForCatalogueId(int catalogueId) noexcept;
    static juce::Colour pedalColour(int colourId) noexcept;

    UniversalFXEngineAudioProcessor& processorRef;
    juce::Label sectionTitle;
    juce::Label displayLabel;
    juce::ComboBox librarySelector;
    juce::TextButton addButton { "ADD TO CHAIN" };
    juce::TextButton removeButton { "REMOVE" };
    juce::Label colourLabel;
    juce::ComboBox colourSelector;
    std::array<std::unique_ptr<PedalTile>, 3> tiles;
    std::array<juce::Slider, 10> universalSliders;
    std::array<juce::Label, 10> universalLabels;
    std::array<juce::RangedAudioParameter*, 10> mappedParameters {};
    int selectedEffect = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GBDVPedalboardComponent)
};
