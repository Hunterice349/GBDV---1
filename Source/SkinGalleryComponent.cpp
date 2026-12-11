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

juce::Image makeBuiltInPreview(int skinId, const juce::String& name)
{
    static constexpr std::array<juce::uint32, 10> backgrounds {{
        0xff11161b, 0xff120b0e, 0xff100b20, 0xff07140f, 0xff10080d,
        0xff201015, 0xff0c1519, 0xff100d0b, 0xff010207, 0xffd9dde1
    }};
    static constexpr std::array<juce::uint32, 10> accents {{
        0xffc3cbd3, 0xffff685d, 0xffc77cff, 0xff70e5ac, 0xffff3658,
        0xffffd34e, 0xff49d8e8, 0xffd6a56c, 0xff9d66ff, 0xffa66a32
    }};
    const auto index = juce::jlimit(0, 9, skinId - 1);
    const auto background = juce::Colour(backgrounds[static_cast<std::size_t>(index)]);
    const auto accent = juce::Colour(accents[static_cast<std::size_t>(index)]);
    juce::Image preview(juce::Image::ARGB, 320, 180, true);
    juce::Graphics g(preview);
    g.setGradientFill(juce::ColourGradient(background.brighter(0.18f), 0.0f, 0.0f,
                                             background.darker(0.72f), 320.0f, 180.0f, false));
    g.fillAll();
    for (int i = 0; i < 7; ++i)
    {
        const float y = 18.0f + static_cast<float>(i) * 25.0f;
        g.setColour(accent.withAlpha(0.10f + 0.025f * static_cast<float>(i)));
        g.drawLine(18.0f, y, 302.0f, y + 8.0f, 1.0f);
    }
    g.setColour(accent.withAlpha(0.24f));
    g.fillEllipse(228.0f, 28.0f, 58.0f, 58.0f);
    g.setColour(accent.withAlpha(0.92f));
    g.drawRoundedRectangle(8.0f, 8.0f, 304.0f, 164.0f, 9.0f, 2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.94f));
    g.setFont(juce::Font(juce::FontOptions(18.0f).withStyle("Bold")));
    g.drawFittedText(name.toUpperCase(), 18, 68, 284, 44,
                     juce::Justification::centred, 2);
    g.setColour(accent);
    g.fillEllipse(151.0f, 135.0f, 18.0f, 18.0f);
    return preview;
}
}

SkinGalleryComponent::SkinGalleryComponent(juce::File directory)
    : skinDirectory(std::move(directory))
{
    setOpaque(false);
    heading.setText("ONE SKIN LIBRARY  /  FACTORY + IMPORTED", juce::dontSendNotification);
    heading.setJustificationType(juce::Justification::centred);
    heading.setColour(juce::Label::textColourId, juce::Colours::white);
    heading.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
    addAndMakeVisible(heading);

    searchEditor.setTextToShowWhenEmpty("SEARCH NAME, COLLECTION, GENRE OR MOOD",
                                         juce::Colour(0xff9d929a));
    searchEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff100e13));
    searchEditor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    searchEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff67404e));
    searchEditor.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffc36a83));
    searchEditor.setFont(juce::Font(juce::FontOptions(13.0f)));
    searchEditor.setInputRestrictions(96);
    searchEditor.onTextChange = [this] { updateVisibleEntries(); };
    addAndMakeVisible(searchEditor);

    categorySelector.addItem("ALL SKINS", 1);
    categorySelector.addItem("FACTORY  /  114", 2);
    categorySelector.addItem("IMPORTED", 3);
    categorySelector.addItem("COLLECTIONS & PROJECTS", 4);
    categorySelector.addItem("GENRES", 5);
    categorySelector.addItem("MOOD", 6);
    categorySelector.addItem("REVIEWED", 7);
    categorySelector.addItem("AWAITING REVIEW", 8);
    categorySelector.setSelectedId(1, juce::dontSendNotification);
    categorySelector.onChange = [this] { updateVisibleEntries(); };
    addAndMakeVisible(categorySelector);

    resultCountLabel.setJustificationType(juce::Justification::centredRight);
    resultCountLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd5a5b2));
    resultCountLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    addAndMakeVisible(resultCountLabel);

    imageList.setRowHeight(88);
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

                const auto readTags = [](const juce::var& value)
                {
                    const auto* tags = value.getArray();
                    juce::StringArray names;
                    if (tags != nullptr)
                        for (const auto& tag : *tags)
                            if (tag.toString().isNotEmpty())
                                names.add(tag.toString());
                    return names.joinIntoString(", ");
                };
                const auto status = item.getProperty("status", {}).toString();
                const bool reviewed = status == "reviewed";
                // Pending artwork must not appear as a real collection/project.
                const auto collectionTags = reviewed
                    ? readTags(item.getProperty("groups", {})) : juce::String{};
                const auto genreTags = readTags(item.getProperty("genres", {}));
                const auto moodTags = readTags(item.getProperty("mood", {}));
                juce::String categorySummary;
                const auto appendSummary = [&categorySummary](const juce::String& prefix,
                                                               const juce::String& tags)
                {
                    if (tags.isEmpty()) return;
                    if (categorySummary.isNotEmpty()) categorySummary += "  |  ";
                    categorySummary += prefix + ": " + tags;
                };
                appendSummary("COLLECTION", collectionTags);
                appendSummary("GENRE", genreTags);
                appendSummary("MOOD", moodTags);
                if (!reviewed)
                {
                    if (categorySummary.isNotEmpty()) categorySummary += "  |  ";
                    categorySummary += "AWAITING VISUAL REVIEW";
                }
                if (categorySummary.isEmpty())
                    categorySummary = "NO CLASSIFICATION TAGS YET";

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
                    entries.push_back({ displayName, {}, 68 + id, data, dataSize, categorySummary, collectionTags, genreTags, moodTags, reviewed });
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
            entries.push_back({ file.getFileName(), file, 0, nullptr, 0, {}, {}, {}, {}, false });
    }

    updateVisibleEntries();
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
    return static_cast<int>(visibleEntryIndices.size());
}

int SkinGalleryComponent::entryIndexForRow(int row) const noexcept
{
    if (row < 0 || row >= static_cast<int>(visibleEntryIndices.size()))
        return -1;
    return visibleEntryIndices[static_cast<std::size_t>(row)];
}

void SkinGalleryComponent::updateVisibleEntries()
{
    visibleEntryIndices.clear();
    const auto query = searchEditor.getText().trim().toLowerCase();
    const int filter = categorySelector.getSelectedId();

    for (int index = 0; index < static_cast<int>(entries.size()); ++index)
    {
        const auto& entry = entries[static_cast<std::size_t>(index)];
        const bool factory = entry.factorySkinId > 0;
        bool include = true;
        switch (filter)
        {
            case 2: include = factory; break;
            case 3: include = !factory; break;
            case 4: include = factory && entry.collectionTags.isNotEmpty(); break;
            case 5: include = factory && entry.genreTags.isNotEmpty(); break;
            case 6: include = factory && entry.moodTags.isNotEmpty(); break;
            case 7: include = factory && entry.reviewed; break;
            case 8: include = factory && !entry.reviewed; break;
            default: break;
        }

        if (include && query.isNotEmpty())
        {
            const auto searchable = (entry.name + " " + entry.categorySummary
                + " " + entry.collectionTags + " " + entry.genreTags + " "
                + entry.moodTags).toLowerCase();
            include = searchable.contains(query);
        }
        if (include)
            visibleEntryIndices.push_back(index);
    }

    imageList.updateContent();
    imageList.deselectAllRows();
    previewImage.setImage({});
    previewCaption.setText("SELECT A SKIN TO PREVIEW", juce::dontSendNotification);
    applyButton.setEnabled(false);
    deleteButton.setEnabled(false);
    resultCountLabel.setText(juce::String(visibleEntryIndices.size()) + " RESULTS",
                             juce::dontSendNotification);
    repaint();
}

void SkinGalleryComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int width, int height, bool selected)
{
    const int entryIndex = entryIndexForRow(row);
    if (entryIndex < 0) return;
    const auto& entry = entries[static_cast<std::size_t>(entryIndex)];
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto bounds = juce::Rectangle<int>(0, 0, width, height).reduced(px(5));
    g.setColour(selected ? juce::Colour(0xff4a2635) : juce::Colour(0xff1a171d));
    g.fillRoundedRectangle(bounds.toFloat(), 6.0f);
    auto preview = bounds.removeFromLeft(px(76)).reduced(px(3));
    const auto thumbnail = getPreviewForEntry(entryIndex);
    if (thumbnail.isValid())
        g.drawImageWithin(thumbnail, preview.getX(), preview.getY(), preview.getWidth(),
                          preview.getHeight(), juce::RectanglePlacement::centred, false);
    g.setColour(juce::Colours::white.withAlpha(0.92f));
    g.setFont(juce::Font(juce::FontOptions(13.0f * uiScale).withStyle("Bold")));
    g.drawText(entry.name, bounds.reduced(px(8), 0).withTrimmedBottom(px(28)),
               juce::Justification::centredLeft, true);
    g.setColour(juce::Colour(0xffb9aab2));
    g.setFont(juce::Font(juce::FontOptions(10.0f * uiScale)));
    const auto detail = entry.factorySkinId > 0
        ? entry.categorySummary : juce::String("IMPORTED SKIN  /  USER LIBRARY");
    g.drawText(detail, bounds.reduced(px(8), 0).withTrimmedTop(px(43)),
               juce::Justification::centredLeft, false);
}

void SkinGalleryComponent::selectedRowsChanged(int row)
{
    const int entryIndex = entryIndexForRow(row);
    const bool valid = entryIndex >= 0;
    applyButton.setEnabled(valid);
    deleteButton.setEnabled(valid
        && entries[static_cast<std::size_t>(entryIndex)].factorySkinId == 0);
    if (valid)
    {
        const auto& entry = entries[static_cast<std::size_t>(entryIndex)];
        previewImage.setImage(getPreviewForEntry(entryIndex));
        previewCaption.setText(entry.name + (entry.factorySkinId > 0
            ? "  /  FACTORY SKIN" : "  /  IMPORTED SKIN"), juce::dontSendNotification);
    }
    else
    {
        previewImage.setImage({});
        previewCaption.setText("SELECT A SKIN TO PREVIEW", juce::dontSendNotification);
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
    const int entryIndex = entryIndexForRow(row);
    if (entryIndex < 0) return;
    const auto& entry = entries[static_cast<std::size_t>(entryIndex)];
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
    const int entryIndex = entryIndexForRow(row);
    if (entryIndex < 0) return;
    const auto file = entries[static_cast<std::size_t>(entryIndex)].file;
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
    heading.setBounds(panel.removeFromTop(px(44)));
    panel.removeFromTop(px(5));

    auto filterRow = panel.removeFromTop(px(36));
    searchEditor.setBounds(filterRow.removeFromLeft(filterRow.getWidth() * 48 / 100).reduced(px(3)));
    categorySelector.setBounds(filterRow.removeFromLeft(filterRow.getWidth() * 70 / 100).reduced(px(3)));
    resultCountLabel.setBounds(filterRow.reduced(px(3)));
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
    imageList.setRowHeight(px(88));
    auto previewContent = previewArea.reduced(px(14));
    previewCaption.setBounds(previewContent.removeFromBottom(px(42)));
    previewContent.removeFromBottom(px(6));
    previewImage.setBounds(previewContent);
}
