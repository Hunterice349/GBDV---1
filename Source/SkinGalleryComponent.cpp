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
    static constexpr std::array<const char*, 40> factoryNames {{
        "08a820fc79158054746f1126e5e61c6c.jpg", "0cd44c88aec7a54237a2d8db14fb6207.jpg",
        "0ff4ae6b71b4974c4d99f2e39942544b.jpg", "10f63a9b42612201c588e736003883ed.jpg",
        "1364b4049517aa1f927f74786593a616.jpg", "19bbee7d8524a2f9ff71b7febfc66006.jpg",
        "200b5993857bfd700872acc40171624f.jpg", "2c5ec09337235e3ab07aac7e4514f2eb.jpg",
        "312aef71d722d085349ae6d37c02ea75.jpg", "3cca208286e6af663a973c5d8b116a94.jpg",
        "3d1510c86574ab238bee223436e38a62.jpg", "3d39d80a46d36fbab066dd5b5d895fb2.jpg",
        "3ed39890c50493ef41660ea8fe2ccb76.jpg", "52700343d80f64f92e3bb0ef14732a1e.jpg",
        "532e9df350e4a048b3463551e3d78dc7.jpg", "6a4c495661d6041d3e8719b7bf965802.jpg",
        "6b30cef178658f831a8550603206e75a.jpg", "73715aab40b5db6910a26f16e44cafba.jpg",
        "7de2432e60623f6c4e9795a869259723.jpg", "7eb837b4cc3b5626521c3b763cde8abd.jpg",
        "80dc44bd930febe4474161fd0af6a909.jpg", "8a4addf89d6629d22bd6314284c5cac7.jpg",
        "9dbdf7d6aa56b8dc987b7cfe1d38af16.jpg", "9e90b5d8f8799d8166bdff8215ed9763.jpg",
        "a4de25b2c11b26762a793951f81c4f1d.jpg", "a9d01a78be0bd1cfd0e8a00ec7840186.jpg",
        "aade6bb2ec10a595994a0802953ae21c.jpg", "ad4c82f134465ddefcbc4c2ab2ca963a.jpg",
        "b25c4fd0bce33a827183f94f94976cdd.jpg", "b27012f6cc56394d7fa2bbb8dffd21ec.jpg",
        "b322396ddf7094ee0c5ad4127c3372f2.jpg", "c2626abc280936aa6072a743353bd6e6.jpg",
        "d142abab1082b92b23bc9b6b075efb2f.jpg", "d4da317814bb24824b22df08e6b2bf14.jpg",
        "d6520215b83965483a2cd3820f88a123.jpg", "d66b08121c1f6343931c29767e09b0a9.jpg",
        "d7e88b6050414d117a1168a0d4af97dc.jpg", "dbc9be59f2308b64f6eedfeb7a88d7d2.jpg",
        "e8ca7c6f51eb137988299f663bf36b1a.jpg", "f8e777ed2de4a28e9487e64bd67a3768.jpg"
    }};

    skinDirectory.createDirectory();
    entries.clear();
    previewCache.clear();

    static constexpr std::array<const char*, 40> factoryDisplayNames {{
        "WITCH HOUSE / UNDERGROUND", "CRYSTAL CASTLES / X-RAY",
        "POP-PUNK / EMO LOGOS", "EMO SKETCH / ALT", "INDUSTRIAL / CYBER",
        "GOTHIC METAL / LOGOS", "DARK SYNTH / SKULL", "GOTH / POST-PUNK ARCHIVE",
        "MARILYN MANSON / PORTRAITS", "WITCH HOUSE / GLITCH", "MARILYN MANSON / HOLY WOOD",
        "PUNK / INDUSTRIAL STREET", "INDUSTRIAL / GAS MASK", "GOTHIC TV / RITUAL",
        "VIOLET / MEDICAL DREAMCORE", "ALT ROCK / POP-PUNK LOGOS", "PASTEL GOTH / WITCH HOUSE",
        "EVANESCENCE / BLUE", "EVANESCENCE / STARS", "EVANESCENCE / GOTHIC",
        "EVANESCENCE / DARK BLUE", "BIOMECH / INDUSTRIAL", "MARILYN MANSON / GREEN",
        "INDUSTRIAL / HARDWARE", "INDUSTRIAL / BAND LOGOS", "DARK ROMANTIC / CLASSICAL",
        "DARK GOTHIC PORTRAIT", "DARKWAVE / POST-PUNK LOGOS", "GOTH / BUTTERFLY",
        "WITCH HOUSE / DREAMCORE", "DREAMCORE / LIMINAL", "CRYSTAL CASTLES / ARCHIVE",
        "EVANESCENCE / GOTHIC ARCHIVE", "ROCK / GRUNGE", "CRYSTAL CASTLES / BLUE",
        "DARK GOTHIC / MOON", "SISTERS OF MERCY / GOTHIC",
        "GOTHIC SKELETON / ETCHING", "POST-HARDCORE / EMO", "GOTHIC / OCCULT GREEN"
    }};

    // Chassis finishes are part of the same library as photographic artwork.
    static constexpr std::array<const char*, 10> chassisNames {{
        "IRONWORKS", "NEON EMBER", "AURORA", "CYBER PULSE", "GOTHIC STREET",
        "PUNK RIOT", "SKATE UNDERGROUND", "DOOM RITUAL", "BLACK ELECTRON", "PORCELAIN STUDIO"
    }};
    for (int i = 0; i < static_cast<int>(chassisNames.size()); ++i)
        entries.push_back({ chassisNames[static_cast<std::size_t>(i)], {}, i + 1, nullptr, 0 });

    // Factory skins are previewable and selectable, but never deletable.
    for (std::size_t skin = 0; skin < factoryNames.size(); ++skin)
    {
        const char* data = nullptr;
        int dataSize = 0;
        for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
        {
            const auto* original = BinaryData::originalFilenames[resource];
            if (original != nullptr
                && juce::File(original).getFileName().equalsIgnoreCase(factoryNames[skin]))
            {
                data = BinaryData::getNamedResource(BinaryData::namedResourceList[resource], dataSize);
                break;
            }
        }
        if (data != nullptr && dataSize > 0)
            entries.push_back({ factoryDisplayNames[skin], {}, 29 + static_cast<int>(skin), data, dataSize });
    }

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
        // Keep only file metadata here. Image decoding is deferred until a row
        // becomes visible or the user selects the skin for a preview.
        if (file.existsAsFile() && file.getSize() > 0
            && file.getSize() <= static_cast<juce::int64>(SkinImageSafety::maxFileBytes))
            entries.push_back({ file.getFileName(), file, 0, nullptr, 0 });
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
    if (entry.factorySkinId >= 1 && entry.factorySkinId <= 10
        && entry.embeddedData == nullptr && !entry.file.existsAsFile())
    {
        static constexpr std::array<juce::uint32, 10> swatchColours {{
            0xff39424b, 0xff30191e, 0xff182b35, 0xff162b35, 0xff2b2029,
            0xff34232a, 0xff292a30, 0xff211d24, 0xff11151b, 0xffe6e1dc
        }};
        image = juce::Image(juce::Image::RGB, 320, 180, true);
        juce::Graphics swatch(image);
        const auto base = juce::Colour(swatchColours[static_cast<std::size_t>(entry.factorySkinId - 1)]);
        swatch.setGradientFill(juce::ColourGradient(base.brighter(0.25f), 0.0f, 0.0f,
            base.darker(0.35f), 320.0f, 180.0f, false));
        swatch.fillAll();
        swatch.setColour(juce::Colours::white.withAlpha(0.22f));
        swatch.drawRoundedRectangle(juce::Rectangle<float>(8.0f, 8.0f, 304.0f, 164.0f), 12.0f, 2.0f);
    }
    else if (entry.embeddedData != nullptr && entry.embeddedDataSize > 0)
    {
        image = juce::ImageFileFormat::loadFrom(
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
    g.drawText(entry.factorySkinId > 0 ? "FACTORY SKIN  /  BUILT-IN"
                                       : "CUSTOM SKIN  /  CAN DELETE",
               bounds.reduced(8, 0).withTrimmedTop(43), juce::Justification::centredLeft, false);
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
