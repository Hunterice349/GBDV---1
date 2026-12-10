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

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int width, int height, bool selected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void importImages();
    void applySelected();
    void deleteSelected();

    struct SkinEntry
    {
        juce::String name;
        juce::Image preview;
        juce::File file;
        int factorySkinId = 0;
    };
    juce::File skinDirectory;
    std::vector<SkinEntry> entries;
    juce::ListBox imageList { "CUSTOM SKINS", this };
    juce::ImageComponent previewImage;
    juce::Label heading, previewCaption;
    juce::TextButton importButton { "IMPORT IMAGES" };
    juce::TextButton applyButton { "APPLY DECAL" };
    juce::TextButton deleteButton { "DELETE" };
    juce::TextButton closeButton { "CLOSE" };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkinGalleryComponent)
};
