#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>

class SkinGalleryComponent final : public juce::Component,
                                   private juce::ListBoxModel
{
public:
    explicit SkinGalleryComponent(juce::File customSkinDirectory);
    ~SkinGalleryComponent() override = default;

    std::function<void(const juce::File&)> onApply;
    std::function<void(int)> onApplyFactory;
    std::function<void(const juce::File&)> onDelete;
    void refresh();
    void paint(juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int width, int height, bool selected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void importImages();
    void applySelected();
    void deleteSelected();
    juce::Image getPreviewForEntry(int row);

    struct SkinEntry
    {
        juce::String name;
        juce::File file;
        int factorySkinId = 0;
        const char* embeddedData = nullptr;
        int embeddedDataSize = 0;
        juce::String categorySummary;
    };
    struct PreviewCacheEntry
    {
        int entryIndex = -1;
        juce::Image image;
    };
    juce::File skinDirectory;
    std::vector<SkinEntry> entries;
    std::vector<PreviewCacheEntry> previewCache;
    juce::ListBox imageList { "SKINS", this };
    juce::ImageComponent previewImage;
    juce::Label heading, previewCaption;
    juce::TextButton importButton { "IMPORT SKINS" };
    juce::TextButton applyButton { "APPLY SKIN" };
    juce::TextButton deleteButton { "DELETE" };
    juce::TextButton closeButton { "CLOSE" };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkinGalleryComponent)
};
