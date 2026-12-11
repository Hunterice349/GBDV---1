#include "SkinGalleryComponent.h"
#include "SkinImageSafety.h"
#include <BinaryData.h>
#include <algorithm>
#include <array>

namespace
{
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

juce::Colour accentForPreview(const juce::Image& image, int skinId)
{
    static constexpr std::array<juce::uint32, 10> builtInAccents {{
        0xffc3cbd3, 0xffff685d, 0xffc77cff, 0xff70e5ac, 0xffff3658,
        0xffffd34e, 0xff49d8e8, 0xffd6a56c, 0xff9d66ff, 0xffa66a32
    }};
    const auto fallback = skinId >= 1 && skinId <= 10
        ? juce::Colour(builtInAccents[static_cast<std::size_t>(skinId - 1)])
        : juce::Colour(0xffd7a0b2);
    if (!image.isValid()) return fallback;

    std::array<float, 24> hueWeights {};
    const int stepX = juce::jmax(1, image.getWidth() / 64);
    const int stepY = juce::jmax(1, image.getHeight() / 64);
    for (int y = 0; y < image.getHeight(); y += stepY)
        for (int x = 0; x < image.getWidth(); x += stepX)
        {
            const auto pixel = image.getPixelAt(x, y);
            const float saturation = pixel.getSaturation();
            const float brightness = pixel.getBrightness();
            if (saturation < 0.28f || brightness < 0.20f) continue;
            const int bin = juce::jlimit(0, 23, static_cast<int>(pixel.getHue() * 24.0f));
            hueWeights[static_cast<std::size_t>(bin)] += saturation * (0.25f + brightness);
        }
    int dominant = 0;
    for (int i = 1; i < static_cast<int>(hueWeights.size()); ++i)
        if (hueWeights[static_cast<std::size_t>(i)] > hueWeights[static_cast<std::size_t>(dominant)])
            dominant = i;
    if (hueWeights[static_cast<std::size_t>(dominant)] <= 0.0f) return fallback;
    return juce::Colour::fromHSV((static_cast<float>(dominant) + 0.5f) / 24.0f,
                                 0.88f, 1.0f, 1.0f);
}

void drawSkinArtwork(juce::Graphics& g, const juce::Image& image,
                     juce::Rectangle<int> destination)
{
    if (!image.isValid() || destination.isEmpty())
        return;

    juce::Graphics::ScopedSaveState state(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

    // A restrained full-bleed layer fills the panel; the complete original image
    // is then drawn above it, contained at full opacity and never cropped.
    g.setOpacity(0.34f);
    g.drawImageWithin(image, destination.getX(), destination.getY(),
                      destination.getWidth(), destination.getHeight(),
                      juce::RectanglePlacement::fillDestination, false);
    g.setOpacity(1.0f);
    g.drawImageWithin(image, destination.getX(), destination.getY(),
                      destination.getWidth(), destination.getHeight(),
                      juce::RectanglePlacement::centred, false);
}
}

void SkinPreviewComponent::paint(juce::Graphics& g)
{
    drawSkinArtwork(g, imageToDraw, getLocalBounds());
}

SkinGalleryComponent::SkinGalleryComponent()
{
    setOpaque(false);
    heading.setText("SKINS", juce::dontSendNotification);
    heading.setJustificationType(juce::Justification::centred);
    heading.setColour(juce::Label::textColourId, selectedAccent);
    heading.setFont(juce::Font(juce::FontOptions(25.0f).withStyle("Bold")));
    addAndMakeVisible(heading);

    searchEditor.setTextToShowWhenEmpty("SEARCH ALL SKINS, PRESETS OR COLLECTIONS",
                                         juce::Colour(0xff9d929a));
    searchEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff100e13));
    searchEditor.setColour(juce::TextEditor::textColourId, selectedAccent.brighter(0.32f));
    searchEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff67404e));
    searchEditor.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffc36a83));
    searchEditor.setFont(juce::Font(juce::FontOptions(16.0f).withStyle("Bold")));
    searchEditor.setInputRestrictions(96);
    searchEditor.onTextChange = [this] { updateVisibleEntries(); };
    addAndMakeVisible(searchEditor);

    resultCountLabel.setJustificationType(juce::Justification::centredRight);
    resultCountLabel.setColour(juce::Label::textColourId, selectedAccent.brighter(0.28f));
    resultCountLabel.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    addAndMakeVisible(resultCountLabel);

    imageList.setRowHeight(96);
    imageList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff101015));
    imageList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff51434b));
    imageList.setOutlineThickness(1);
    addAndMakeVisible(imageList);

    addAndMakeVisible(previewImage);
    previewCaption.setJustificationType(juce::Justification::centred);
    previewCaption.setColour(juce::Label::textColourId, selectedAccent.brighter(0.28f));
    previewCaption.setFont(juce::Font(juce::FontOptions(16.0f).withStyle("Bold")));
    previewCaption.setText("SELECT SKIN TO PREVIEW", juce::dontSendNotification);
    addAndMakeVisible(previewCaption);

    for (auto* button : { &applyButton, &closeButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff302a33));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff713b50));
        button->setColour(juce::TextButton::textColourOffId, selectedAccent.brighter(0.30f));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
        addAndMakeVisible(button);
    }
    applyButton.onClick = [this] { applySelected(); };
    closeButton.onClick = [this] { setVisible(false); };
    refresh();
}

void SkinGalleryComponent::refresh()
{
    entries.clear();
    previewCache.clear();

    // Built-in finishes and photo artwork share one browser and one selection flow.
    static constexpr const char* builtInNames[] {
        "IRONWORKS", "NEON EMBER", "AURORA", "CYBER PULSE", "GOTHIC STREET",
        "PUNK RIOT", "SKATE UNDERGROUND", "DOOM RITUAL", "BLACK ELECTRON", "PORCELAIN STUDIO"
    };
    for (int i = 0; i < 10; ++i)
        {
            entries.push_back({ builtInNames[i], i + 1, nullptr, 0,
                                "BUILT-IN FACTORY FINISH", {}, {}, {}, true });
            entries.back().identityLabel = "FACTORY FINISH  " + juce::String(i + 1).paddedLeft('0', 2) + " / 10";
        }

    // Preserve the original 40 factory photos and their stable UI IDs (29..68).
    static constexpr std::array<const char*, 40> legacyFileNames {{
        "08a820fc79158054746f1126e5e61c6c.jpg",
        "0cd44c88aec7a54237a2d8db14fb6207.jpg",
        "0ff4ae6b71b4974c4d99f2e39942544b.jpg",
        "10f63a9b42612201c588e736003883ed.jpg",
        "1364b4049517aa1f927f74786593a616.jpg",
        "19bbee7d8524a2f9ff71b7febfc66006.jpg",
        "200b5993857bfd700872acc40171624f.jpg",
        "2c5ec09337235e3ab07aac7e4514f2eb.jpg",
        "312aef71d722d085349ae6d37c02ea75.jpg",
        "3cca208286e6af663a973c5d8b116a94.jpg",
        "3d1510c86574ab238bee223436e38a62.jpg",
        "3d39d80a46d36fbab066dd5b5d895fb2.jpg",
        "3ed39890c50493ef41660ea8fe2ccb76.jpg",
        "52700343d80f64f92e3bb0ef14732a1e.jpg",
        "532e9df350e4a048b3463551e3d78dc7.jpg",
        "6a4c495661d6041d3e8719b7bf965802.jpg",
        "6b30cef178658f831a8550603206e75a.jpg",
        "73715aab40b5db6910a26f16e44cafba.jpg",
        "7de2432e60623f6c4e9795a869259723.jpg",
        "7eb837b4cc3b5626521c3b763cde8abd.jpg",
        "80dc44bd930febe4474161fd0af6a909.jpg",
        "8a4addf89d6629d22bd6314284c5cac7.jpg",
        "9dbdf7d6aa56b8dc987b7cfe1d38af16.jpg",
        "9e90b5d8f8799d8166bdff8215ed9763.jpg",
        "a4de25b2c11b26762a793951f81c4f1d.jpg",
        "a9d01a78be0bd1cfd0e8a00ec7840186.jpg",
        "aade6bb2ec10a595994a0802953ae21c.jpg",
        "ad4c82f134465ddefcbc4c2ab2ca963a.jpg",
        "b25c4fd0bce33a827183f94f94976cdd.jpg",
        "b27012f6cc56394d7fa2bbb8dffd21ec.jpg",
        "b322396ddf7094ee0c5ad4127c3372f2.jpg",
        "c2626abc280936aa6072a743353bd6e6.jpg",
        "d142abab1082b92b23bc9b6b075efb2f.jpg",
        "d4da317814bb24824b22df08e6b2bf14.jpg",
        "d6520215b83965483a2cd3820f88a123.jpg",
        "d66b08121c1f6343931c29767e09b0a9.jpg",
        "d7e88b6050414d117a1168a0d4af97dc.jpg",
        "dbc9be59f2308b64f6eedfeb7a88d7d2.jpg",
        "e8ca7c6f51eb137988299f663bf36b1a.jpg",
        "f8e777ed2de4a28e9487e64bd67a3768.jpg"
    }};
    static constexpr std::array<const char*, 40> legacyDisplayNames {{
        "WITCH HOUSE / UNDERGROUND",
        "CRYSTAL CASTLES / X-RAY",
        "POP-PUNK / EMO LOGOS",
        "EMO SKETCH / ALT",
        "INDUSTRIAL / CYBER",
        "GOTHIC METAL / LOGOS",
        "DARK SYNTH / SKULL",
        "GOTH / POST-PUNK ARCHIVE",
        "MARILYN MANSON / PORTRAITS",
        "WITCH HOUSE / GLITCH",
        "MARILYN MANSON / HOLY WOOD",
        "PUNK / INDUSTRIAL STREET",
        "INDUSTRIAL / GAS MASK",
        "GOTHIC TV / RITUAL",
        "VIOLET / MEDICAL DREAMCORE",
        "ALT ROCK / POP-PUNK LOGOS",
        "PASTEL GOTH / WITCH HOUSE",
        "EVANESCENCE / BLUE",
        "EVANESCENCE / STARS",
        "EVANESCENCE / GOTHIC",
        "EVANESCENCE / DARK BLUE",
        "BIOMECH / INDUSTRIAL",
        "MARILYN MANSON / GREEN",
        "INDUSTRIAL / HARDWARE",
        "INDUSTRIAL / BAND LOGOS",
        "DARK ROMANTIC / CLASSICAL",
        "DARK GOTHIC PORTRAIT",
        "DARKWAVE / POST-PUNK LOGOS",
        "GOTH / BUTTERFLY",
        "WITCH HOUSE / DREAMCORE",
        "DREAMCORE / LIMINAL",
        "CRYSTAL CASTLES / ARCHIVE",
        "EVANESCENCE / GOTHIC ARCHIVE",
        "ROCK / GRUNGE",
        "CRYSTAL CASTLES / BLUE",
        "DARK GOTHIC / MOON",
        "SISTERS OF MERCY / GOTHIC",
        "GOTHIC SKELETON / ETCHING",
        "POST-HARDCORE / EMO",
        "GOTHIC / OCCULT GREEN"
    }};
    for (std::size_t i = 0; i < legacyFileNames.size(); ++i)
    {
        const char* data = nullptr;
        int dataSize = 0;
        for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
        {
            const auto* original = BinaryData::originalFilenames[resource];
            if (original != nullptr
                && juce::File(original).getFileName().equalsIgnoreCase(legacyFileNames[i]))
            {
                data = BinaryData::getNamedResource(BinaryData::namedResourceList[resource], dataSize);
                break;
            }
        }
        if (data != nullptr && dataSize > 0)
        {
            const auto name = juce::String(legacyDisplayNames[i]);
            {
                entries.push_back({ name, 29 + static_cast<int>(i), data, dataSize,
                    juce::String("LEGACY FACTORY PHOTO  /  ") + name,
                    "LEGACY FACTORY", {}, {}, true });
                entries.back().identityLabel = "ARCHIVE PHOTO  " + juce::String(static_cast<int>(i) + 1).paddedLeft('0', 2) + " / 40";
            }
        }
    }

    // The embedded JSON is the single source of truth for all 114 factory artworks.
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
                    categorySummary = "PHOTO SKIN";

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
                {
                    entries.push_back({ displayName, 68 + id, data, dataSize, categorySummary, collectionTags, genreTags, moodTags, reviewed });
                    entries.back().identityLabel = "CURATED PHOTO  " + juce::String(id).paddedLeft('0', 3) + " / 114";
                }
            }
        }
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

    auto& entry = entries[static_cast<std::size_t>(row)];
    juce::Image image;
    if (entry.factorySkinId >= 1 && entry.factorySkinId <= 10)
    {
        image = makeBuiltInPreview(entry.factorySkinId, entry.name);
    }
    else if (entry.embeddedData != nullptr && entry.embeddedDataSize > 0)
    {
        image = SkinImageSafety::loadFromData(
            entry.embeddedData, static_cast<std::size_t>(entry.embeddedDataSize));
    }

    // Reject pathological decoded dimensions and retain only compact previews.
    if (!image.isValid())
        return {};

    constexpr int maxPreviewDimension = 640;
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
        entry.accentColour = accentForPreview(image, entry.factorySkinId);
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

    for (int index = 0; index < static_cast<int>(entries.size()); ++index)
    {
        const auto& entry = entries[static_cast<std::size_t>(index)];
        bool include = true;
        if (query.isNotEmpty())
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
    resultCountLabel.setText(juce::String(visibleEntryIndices.size()) + " RESULTS",
                             juce::dontSendNotification);
    repaint();
}

void SkinGalleryComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int width, int height, bool selected)
{
    const int entryIndex = entryIndexForRow(row);
    if (entryIndex < 0) return;
    const auto thumbnail = getPreviewForEntry(entryIndex);
    const auto& entry = entries[static_cast<std::size_t>(entryIndex)];
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    const float textScale = juce::jmax(0.80f, uiScale);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto bounds = juce::Rectangle<int>(0, 0, width, height).reduced(px(5));
    const auto accent = entry.accentColour;
    g.setColour(selected ? accent.darker(0.72f).withAlpha(0.96f)
                         : juce::Colour(0xff17151b));
    g.fillRoundedRectangle(bounds.toFloat(), 7.0f);
    g.setColour(accent.withAlpha(selected ? 0.96f : 0.44f));
    g.drawRoundedRectangle(bounds.toFloat(), 7.0f, selected ? 1.8f : 1.0f);

    auto preview = bounds.removeFromLeft(px(84)).reduced(px(3));
    if (thumbnail.isValid()) drawSkinArtwork(g, thumbnail, preview);

    auto textBounds = bounds.reduced(px(9), px(3));
    auto titleBounds = textBounds.removeFromTop(px(25));
    g.setColour(accent.isLight() ? accent.darker(0.22f) : accent.brighter(0.42f));
    g.setFont(juce::Font(juce::FontOptions(18.0f * textScale).withStyle("Bold")));
    g.drawFittedText(entry.name, titleBounds, juce::Justification::centredLeft, 1);

    textBounds.removeFromTop(px(1));
    g.setColour(accent.isLight() ? accent.darker(0.42f) : accent.brighter(0.25f));
    g.setFont(juce::Font(juce::FontOptions(12.5f * textScale).withStyle("Bold")));
    const auto details = entry.identityLabel + "  /  " + entry.categorySummary;
    g.drawFittedText(details, textBounds, juce::Justification::centredLeft, 2);
}

void SkinGalleryComponent::selectedRowsChanged(int row)
{
    const int entryIndex = entryIndexForRow(row);
    const bool valid = entryIndex >= 0;
    applyButton.setEnabled(valid);
    if (valid)
    {
        previewImage.setImage(getPreviewForEntry(entryIndex));
        const auto& entry = entries[static_cast<std::size_t>(entryIndex)];
        selectedAccent = entry.accentColour;
        const auto readableAccent = selectedAccent.isLight()
            ? selectedAccent.darker(0.38f) : selectedAccent.brighter(0.30f);
        heading.setColour(juce::Label::textColourId, readableAccent);
        previewCaption.setColour(juce::Label::textColourId, readableAccent);
        resultCountLabel.setColour(juce::Label::textColourId, readableAccent);
        searchEditor.setColour(juce::TextEditor::textColourId, readableAccent);
        applyButton.setColour(juce::TextButton::textColourOffId, readableAccent);
        closeButton.setColour(juce::TextButton::textColourOffId, readableAccent);
        previewCaption.setText(entry.identityLabel + "  /  " + entry.name, juce::dontSendNotification);
    }
    else
    {
        previewImage.setImage({});
        previewCaption.setText("SELECT A SKIN TO PREVIEW", juce::dontSendNotification);
    }
    repaint();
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
    setVisible(false);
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
    g.setColour(selectedAccent.withAlpha(0.92f));
    g.drawRoundedRectangle(previewFrame, 10.0f * uiScale, 1.4f * uiScale);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawLine(previewFrame.getX() + 8.0f * uiScale, previewFrame.getY() + 2.0f * uiScale,
               previewFrame.getRight() - 8.0f * uiScale, previewFrame.getY() + 2.0f * uiScale, 1.0f * uiScale);
    g.setColour(selectedAccent);
    g.drawRoundedRectangle(panel, 16.0f, 2.0f);
}

void SkinGalleryComponent::resized()
{
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 1160.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto panel = getLocalBounds().reduced(px(42));
    heading.setBounds(panel.removeFromTop(px(44)));
    panel.removeFromTop(px(5));

    auto searchRow = panel.removeFromTop(px(36));
    searchEditor.setBounds(searchRow.removeFromLeft(searchRow.getWidth() * 78 / 100).reduced(px(3)));
    resultCountLabel.setBounds(searchRow.reduced(px(3)));
    panel.removeFromTop(px(8));

    auto bottom = panel.removeFromBottom(px(44));
    const int buttonWidth = bottom.getWidth() / 2;
    applyButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(px(3)));
    closeButton.setBounds(bottom.reduced(px(3)));

    panel = panel.reduced(px(2));
    auto previewArea = panel.removeFromRight(juce::jmax(px(220), panel.getWidth() * 2 / 5));
    panel.removeFromRight(px(16));
    imageList.setBounds(panel);
    imageList.setRowHeight(px(112));
    auto previewContent = previewArea.reduced(px(14));
    previewCaption.setBounds(previewContent.removeFromBottom(px(42)));
    previewContent.removeFromBottom(px(6));
    previewImage.setBounds(previewContent);
}
