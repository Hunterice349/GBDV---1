#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>

class SkinPreviewComponent final : public juce::Component
{
public:
    void setImage(const juce::Image& image) { imageToDraw = image; repaint(); }
    void paint(juce::Graphics& g) override;

private:
    juce::Image imageToDraw;
};

class SkinGalleryComponent final : public juce::Component,
                                   private juce::ListBoxModel
{
public:
    SkinGalleryComponent();
    ~SkinGalleryComponent() override = default;

    std::function<void(int)> onApplyFactory;
    void refresh();
    void setAccentOverride(juce::Colour colour);
    void paint(juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int width, int height, bool selected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void applySelected();
    void updateVisibleEntries();
    void updateAccentColours();
    int entryIndexForRow(int row) const noexcept;
    juce::Image getPreviewForEntry(int entryIndex);

    struct SkinEntry
    {
        juce::String name;
        int factorySkinId = 0;
        const char* embeddedData = nullptr;
        int embeddedDataSize = 0;
        juce::String categorySummary;
        juce::String collectionTags;
        juce::String genreTags;
        juce::String moodTags;
        bool reviewed = false;
        juce::String identityLabel;
        juce::Colour accentColour { 0xffff685d };
        juce::File artworkFile;
    };
    struct PreviewCacheEntry
    {
        int entryIndex = -1;
        juce::Image image;
    };
    std::vector<SkinEntry> entries;
    std::vector<PreviewCacheEntry> previewCache;
    std::vector<int> visibleEntryIndices;
    juce::TextEditor searchEditor;
    juce::Label resultCountLabel;
    juce::ListBox imageList { "SKINS", this };
    SkinPreviewComponent previewImage;
    juce::Label heading, previewCaption;
    juce::Colour activeAccent { 0xffff685d };
    juce::Colour selectedAccent { 0xffff685d };
    juce::TextButton applyButton { "APPLY SKIN" };
    juce::TextButton closeButton { "CLOSE" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkinGalleryComponent)
};
