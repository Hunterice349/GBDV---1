#include "SkinGalleryComponent.h"
#include "SkinImageSafety.h"
#include <BinaryData.h>
#include <algorithm>

namespace
{
bool isSupportedSkinImage(const juce::File& file)
{
    const auto ext = file.getFileExtension().toLowerCase();
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".gif";
}
}

SkinGalleryComponent::SkinGalleryComponent(juce::File directory)
    : skinDirectory(std::move(directory))
{
    setOpaque(false);
    heading.setText("SKIN LIBRARY  /  FACTORY + IMPORTED", juce::dontSendNotification);
    heading.setJustificationType(juce::Justification::centred);
    heading.setColour(juce::Label::textColourId, juce::Colours::white);
    heading.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
    addAndMakeVisible(heading);

    imageList.setRowHeight(78);
    imageList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff101015));
    imageList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff51434b));
    imageList.setOutlineThickness(1);
    addAndMakeVisible(imageList);

    previewImage.setImagePlacement(juce::RectanglePlacement::centred);
    addAndMakeVisible(previewImage);
    previewCaption.setJustificationType(juce::Justification::centred);
    previewCaption.setColour(juce::Label::textColourId, juce::Colour(0xffffd6dc));
    previewCaption.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    previewCaption.setText("SELECT SKIN TO PREVIEW", juce::dontSendNotification);
    addAndMakeVisible(previewCaption);

    for (auto* button : { &importButton, &applyButton, &deleteButton, &closeButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xfff2f0f1));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffffdfe5));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xff29252b));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(0xff17141a));
        addAndMakeVisible(button);
    }
    importButton.onClick = [this] { importImages(); };
    applyButton.onClick = [this] { applySelected(); };
    deleteButton.onClick = [this] { deleteSelected(); };
    closeButton.onClick = [this] { setVisible(false); };
    refresh();
}

void SkinGalleryComponent::refresh()
{
    skinDirectory.createDirectory();
    entries.clear();
    previewCache.clear();

    // The embedded JSON is the single source of truth for all factory artwork.
    const char* catalogueData = nullptr;
    int catalogueSize = 0;
    for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
    {
        const auto* original = BinaryData::originalFilenames[resource];
        if (original != nullptr
            && juce::File(original).getFileName().equalsIgnoreCase("skin-library.json"))
        {
            catalogueData = BinaryData::getNamedResource(
                BinaryData::namedResourceList[resource], catalogueSize);
            break;
        }
    }

    if (catalogueData != nullptr && catalogueSize > 0)
    {
        const auto catalogue = juce::JSON::parse(
            juce::String::fromUTF8(catalogueData, catalogueSize));
        const auto artworkEntriesValue = catalogue.getProperty("entries", juce::var());
        const auto* artworkEntries = artworkEntriesValue.getArray();
        if (artworkEntries != nullptr)
        {
            for (const auto& item : *artworkEntries)
            {
                const int id = static_cast<int>(item.getProperty("id", 0));
                const auto source = item.getProperty("source", {}).toString();
                const auto displayName = item.getProperty("displayName", {}).toString();
                if (id < 1 || id > 114 || displayName.isEmpty())
                    continue;

                juce::String categorySummary;
                const auto appendTags = [&categorySummary](const juce::var& value, const juce::String& prefix)
                {
                    const auto* tags = value.getArray();
                    if (tags == nullptr || tags->isEmpty())
                        return;
                    juce::StringArray names;
                    for (const auto& tag : *tags)
                        if (tag.toString().isNotEmpty())
                            names.add(tag.toString());
                    if (names.isEmpty())
                        return;
                    if (categorySummary.isNotEmpty())
                        categorySummary += "  |  ";
                    categorySummary += prefix + ": " + names.joinIntoString(", ");
                };
                appendTags(item.getProperty("groups", {}), "STYLE");
                appendTags(item.getProperty("genres", {}), "GENRE");
                appendTags(item.getProperty("subgenres", {}), "SUBGENRE");
                appendTags(item.getProperty("mood", {}), "MOOD");
                if (categorySummary.isEmpty())
                    categorySummary = "PENDING VISUAL CLASSIFICATION";
                if (item.getProperty("status", {}).toString() == "pending_visual_review")
                    categorySummary = "PENDING VISUAL REVIEW  |  " + categorySummary;

                const auto expectedFileName = juce::File(source).getFileName();
                const char* data = nullptr;
                int dataSize = 0;
                for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
                {
                    const auto* original = BinaryData::originalFilenames[resource];
                    if (original != nullptr
                        && juce::File(original).getFileName().equalsIgnoreCase(expectedFileName))
                    {
                        data = BinaryData::getNamedResource(
                            BinaryData::namedResourceList[resource], dataSize);
                        break;
                    }
                }
                if (data != nullptr && dataSize > 0)
                    entries.push_back({ displayName, {}, 68 + id, data, dataSize, categorySummary });
            }
        }
    }

    // Preserve user-imported skins alongside the new 114 factory artworks.
    // These remain removable and are decoded only when previewed.
    std::vector<juce::File> customFiles;
    for (const auto& file : skinDirectory.findChildFiles(juce::File::findFiles, false))
        if (isSupportedSkinImage(file))
            customFiles.push_back(file);

    std::sort(customFiles.begin(), customFiles.end(), [](const juce::File& a, const juce::File& b)
    {
        return a.getFileName().compareIgnoreCase(b.getFileName()) < 0;
    });

    for (const auto& file : customFiles)
    {
        if (file.existsAsFile() && file.getSize() > 0
            && file.getSize() <= static_cast<juce::int64>(SkinImageSafety::maxFileBytes))
            entries.push_back({ file.getFileName(), file, 0, nullptr, 0, {} });
    }

    imageList.updateContent();
    imageList.deselectAllRows();
    previewImage.setImage({});
    previewCaption.setText("SELECT SKIN TO PREVIEW", juce::dontSendNotification);
    applyButton.setEnabled(false);
    deleteButton.setEnabled(false);
    repaint();
}

juce::Image SkinGalleryComponent::getPreviewForEntry(int row)
{
    if (row < 0 || row >= static_cast<int>(entries.size()))
        return {};

    const auto cached = std::find_if(previewCache.begin(), previewCache.end(),
        [row](const PreviewCacheEntry& item) { return item.entryIndex == row; });
    if (cached != previewCache.end())
    {
        auto image = cached->image;
        auto item = std::move(*cached);
        previewCache.erase(cached);
        previewCache.push_back(std::move(item));
        return image;
    }

    const auto& entry = entries[static_cast<std::size_t>(row)];
    juce::Image image;
    if (entry.embeddedData != nullptr && entry.embeddedDataSize > 0)
    {
        image = SkinImageSafety::loadFromData(
            entry.embeddedData, static_cast<std::size_t>(entry.embeddedDataSize));
    }
    else if (entry.file.existsAsFile())
    {
        image = SkinImageSafety::loadFromFile(entry.file);
    }

    // Reject pathological decoded dimensions and retain only compact previews.
    if (!image.isValid())
        return {};

    constexpr int maxPreviewDimension = 320;
    const auto largestDimension = juce::jmax(image.getWidth(), image.getHeight());
    if (largestDimension > maxPreviewDimension)
    {
        const auto scale = static_cast<float>(maxPreviewDimension)
            / static_cast<float>(largestDimension);
        const auto width = juce::jmax(1, juce::roundToInt(image.getWidth() * scale));
        const auto height = juce::jmax(1, juce::roundToInt(image.getHeight() * scale));
        image = image.rescaled(width, height, juce::Graphics::highResamplingQuality);
    }

    if (image.isValid())
    {
        previewCache.push_back({ row, image });
        constexpr std::size_t maxCachedPreviews = 6;
        if (previewCache.size() > maxCachedPreviews)
            previewCache.erase(previewCache.begin());
    }

    return image;
}

void SkinGalleryComponent::visibilityChanged()
{
    if (!isVisible())
    {
        // The gallery is hidden after close/apply and when the host powers down.
        // Release decoded custom/factory previews immediately; keep only metadata.
        previewCache.clear();
        previewImage.setImage({});
        previewCaption.setText("SELECT SKIN TO PREVIEW", juce::dontSendNotification);
    }
}

int SkinGalleryComponent::getNumRows()
{
    return static_cast<int>(entries.size());
}

void SkinGalleryComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(entries.size())) return;
    const auto& entry = entries[static_cast<std::size_t>(row)];
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto bounds = juce::Rectangle<int>(0, 0, width, height).reduced(px(5));
    g.setColour(selected ? juce::Colour(0xff4a2635) : juce::Colour(0xff1a171d));
    g.fillRoundedRectangle(bounds.toFloat(), 6.0f);
    auto preview = bounds.removeFromLeft(px(76)).reduced(px(3));
    const auto thumbnail = getPreviewForEntry(row);
    if (thumbnail.isValid())
        g.drawImageWithin(thumbnail, preview.getX(), preview.getY(), preview.getWidth(),
                          preview.getHeight(), juce::RectanglePlacement::centred, false);
    g.setColour(juce::Colours::white.withAlpha(0.92f));
    g.setFont(juce::Font(juce::FontOptions(12.0f * uiScale).withStyle("Bold")));
    g.drawText(entry.name, bounds.reduced(px(8), 0), juce::Justification::centredLeft, true);
    g.setColour(juce::Colour(0xffb9aab2));
    g.setFont(juce::Font(juce::FontOptions(10.0f * uiScale)));
    const auto detail = entry.factorySkinId > 0
        ? entry.categorySummary : juce::String("CUSTOM SKIN  /  CAN DELETE");
    g.drawText(detail, bounds.reduced(8, 0).withTrimmedTop(43),
               juce::Justification::centredLeft, false);
}

void SkinGalleryComponent::selectedRowsChanged(int row)
{
    const bool valid = row >= 0 && row < static_cast<int>(entries.size());
    applyButton.setEnabled(valid);
    deleteButton.setEnabled(valid && entries[static_cast<std::size_t>(row)].factorySkinId == 0);
    if (valid)
    {
        const auto& entry = entries[static_cast<std::size_t>(row)];
        previewImage.setImage(getPreviewForEntry(row));
        previewCaption.setText(entry.name + (entry.factorySkinId > 0
            ? "  /  FACTORY COLLECTION" : "  /  IMPORTED SKIN"), juce::dontSendNotification);
    }
    else
    {
        previewImage.setImage({});
        previewCaption.setText("SELECT SKIN TO PREVIEW", juce::dontSendNotification);
    }
    repaint();
}

void SkinGalleryComponent::importImages()
{
    chooser = std::make_unique<juce::FileChooser>(
        "Import skins", juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
        "*.png;*.jpg;*.jpeg;*.gif");
    juce::Component::SafePointer<SkinGalleryComponent> safeThis(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::canSelectMultipleItems,
        [safeThis](const juce::FileChooser& fc)
        {
            if (safeThis == nullptr) return;
            const auto selected = fc.getResults();
            for (const auto& source : selected)
            {
                if (!source.existsAsFile() || !isSupportedSkinImage(source)
                    || source.getSize() <= 0
                    || source.getSize() > static_cast<juce::int64>(SkinImageSafety::maxFileBytes))
                    continue;
                // Validate dimensions from the bounded file header before decoding.
                const auto decoded = SkinImageSafety::loadFromFile(source);
                if (!decoded.isValid())
                    continue;
                auto target = safeThis->skinDirectory.getNonexistentChildFile(
                    source.getFileNameWithoutExtension(), source.getFileExtension(), false);
                if (!source.copyFileTo(target))
                    continue;
            }
            safeThis->refresh();
        });
}

void SkinGalleryComponent::applySelected()
{
    const int row = imageList.getSelectedRow();
    if (row < 0 || row >= static_cast<int>(entries.size())) return;
    const auto& entry = entries[static_cast<std::size_t>(row)];
    if (entry.factorySkinId > 0)
    {
        if (onApplyFactory) onApplyFactory(entry.factorySkinId);
    }
    else if (onApply)
        onApply(entry.file);
    setVisible(false);
}

void SkinGalleryComponent::deleteSelected()
{
    const int row = imageList.getSelectedRow();
    if (row < 0 || row >= static_cast<int>(entries.size())) return;
    const auto file = entries[static_cast<std::size_t>(row)].file;
    if (file == juce::File()) return;
    if (file.getParentDirectory() != skinDirectory) return;
    // JUCE is built with modal loops disabled for plugin safety. Use the
    // asynchronous confirmation API so this dialog never blocks the audio host.
    juce::Component::SafePointer<SkinGalleryComponent> safeThis(this);
    juce::AlertWindow::showOkCancelBox(juce::AlertWindow::WarningIcon,
        "Delete custom skin?", "This removes the imported image from the custom skin library.",
        "DELETE", "CANCEL", this,
        juce::ModalCallbackFunction::create([safeThis, file](int result)
        {
            if (result != 1 || safeThis == nullptr)
                return;

            if (safeThis->onDelete)
                safeThis->onDelete(file);

            file.deleteFile();
            safeThis->refresh();
        }));
}

void SkinGalleryComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.78f));
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    auto panel = getLocalBounds().toFloat().reduced(42.0f * uiScale);
    g.setColour(juce::Colour(0xff17131b));
    g.fillRoundedRectangle(panel, 16.0f);
    auto previewFrame = previewImage.getBounds().toFloat().expanded(9.0f, 9.0f);
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillRoundedRectangle(previewFrame.translated(0.0f, 3.0f * uiScale), 10.0f * uiScale);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff30242d),
        previewFrame.getTopLeft(), juce::Colour(0xff09090d),
        previewFrame.getBottomRight(), false));
    g.fillRoundedRectangle(previewFrame, 10.0f * uiScale);
    g.setColour(juce::Colour(0xffa64c63).withAlpha(0.82f));
    g.drawRoundedRectangle(previewFrame, 10.0f * uiScale, 1.4f * uiScale);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawLine(previewFrame.getX() + 8.0f * uiScale, previewFrame.getY() + 2.0f * uiScale,
               previewFrame.getRight() - 8.0f * uiScale, previewFrame.getY() + 2.0f * uiScale, 1.0f * uiScale);
    g.setColour(juce::Colour(0xffa64c63));
    g.drawRoundedRectangle(panel, 16.0f, 2.0f);
}

void SkinGalleryComponent::resized()
{
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto panel = getLocalBounds().reduced(px(42));
    auto top = panel.removeFromTop(px(48));
    heading.setBounds(top);
    panel.removeFromTop(px(8));
    auto bottom = panel.removeFromBottom(px(44));
    const int buttonWidth = bottom.getWidth() / 4;
    importButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(px(3)));
    applyButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(px(3)));
    deleteButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(px(3)));
    closeButton.setBounds(bottom.reduced(px(3)));

    panel = panel.reduced(px(2));
    auto previewArea = panel.removeFromRight(juce::jmax(px(220), panel.getWidth() * 2 / 5));
    panel.removeFromRight(px(16));
    imageList.setBounds(panel);
    imageList.setRowHeight(px(78));
    auto previewContent = previewArea.reduced(px(14));
    previewCaption.setBounds(previewContent.removeFromBottom(px(34)));
    previewContent.removeFromBottom(px(6));
    previewImage.setBounds(previewContent);
}
