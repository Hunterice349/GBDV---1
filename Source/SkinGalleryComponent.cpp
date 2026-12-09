#include "SkinGalleryComponent.h"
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
    heading.setText("SKIN LIBRARY  /  CUSTOM ARTWORK", juce::dontSendNotification);
    heading.setJustificationType(juce::Justification::centred);
    heading.setColour(juce::Label::textColourId, juce::Colours::white);
    heading.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
    addAndMakeVisible(heading);

    imageList.setRowHeight(88);
    imageList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff101015));
    imageList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff51434b));
    imageList.setOutlineThickness(1);
    addAndMakeVisible(imageList);

    for (auto* button : { &importButton, &applyButton, &deleteButton, &closeButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff30242d));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff8c3446));
        button->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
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
    images.clear();
    for (const auto& file : skinDirectory.findChildFiles(juce::File::findFiles, false))
        if (isSupportedSkinImage(file))
            images.push_back(file);
    std::sort(images.begin(), images.end(), [](const juce::File& a, const juce::File& b)
    {
        return a.getFileName().compareIgnoreCase(b.getFileName()) < 0;
    });
    imageList.updateContent();
    imageList.deselectAllRows();
    applyButton.setEnabled(false);
    deleteButton.setEnabled(false);
    repaint();
}

int SkinGalleryComponent::getNumRows()
{
    return static_cast<int>(images.size());
}

void SkinGalleryComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(images.size())) return;
    auto bounds = juce::Rectangle<int>(0, 0, width, height).reduced(5);
    g.setColour(selected ? juce::Colour(0xff4a2635) : juce::Colour(0xff1a171d));
    g.fillRoundedRectangle(bounds.toFloat(), 6.0f);
    const auto image = juce::ImageFileFormat::loadFrom(images[static_cast<std::size_t>(row)]);
    auto preview = bounds.removeFromLeft(76).reduced(3);
    if (image.isValid())
        g.drawImageWithin(image, preview.getX(), preview.getY(), preview.getWidth(),
                          preview.getHeight(), juce::RectanglePlacement::centred, false);
    g.setColour(juce::Colours::white.withAlpha(0.92f));
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText(images[static_cast<std::size_t>(row)].getFileName(),
               bounds.reduced(8, 0), juce::Justification::centredLeft, true);
    g.setColour(juce::Colour(0xffb9aab2));
    g.setFont(juce::Font(10.0f));
    g.drawText("USER DECAL  /  CLICK TO SELECT", bounds.reduced(8, 0).withTrimmedTop(43),
               juce::Justification::centredLeft, false);
}

void SkinGalleryComponent::selectedRowsChanged(int row)
{
    const bool valid = row >= 0 && row < static_cast<int>(images.size());
    applyButton.setEnabled(valid);
    deleteButton.setEnabled(valid);
}

void SkinGalleryComponent::importImages()
{
    chooser = std::make_unique<juce::FileChooser>(
        "Import skin artwork", juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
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
                    || source.getSize() <= 0 || source.getSize() > 20 * 1024 * 1024)
                    continue;
                const auto decoded = juce::ImageFileFormat::loadFrom(source);
                if (!decoded.isValid() || decoded.getWidth() > 12000 || decoded.getHeight() > 12000)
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
    if (row < 0 || row >= static_cast<int>(images.size())) return;
    if (onApply) onApply(images[static_cast<std::size_t>(row)]);
    setVisible(false);
}

void SkinGalleryComponent::deleteSelected()
{
    const int row = imageList.getSelectedRow();
    if (row < 0 || row >= static_cast<int>(images.size())) return;
    const auto file = images[static_cast<std::size_t>(row)];
    if (file.getParentDirectory() != skinDirectory) return;
    if (juce::AlertWindow::showOkCancelBox(juce::AlertWindow::WarningIcon,
        "Delete custom skin?", "This removes the imported image from the custom skin library.",
        "DELETE", "CANCEL"))
    {
        if (onDelete) onDelete(file);
        file.deleteFile();
        refresh();
    }
}

void SkinGalleryComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.78f));
    auto panel = getLocalBounds().toFloat().reduced(42.0f);
    g.setColour(juce::Colour(0xff17131b));
    g.fillRoundedRectangle(panel, 16.0f);
    g.setColour(juce::Colour(0xffa64c63));
    g.drawRoundedRectangle(panel, 16.0f, 2.0f);
}

void SkinGalleryComponent::resized()
{
    auto panel = getLocalBounds().reduced(42);
    auto top = panel.removeFromTop(48);
    heading.setBounds(top);
    panel.removeFromTop(8);
    auto bottom = panel.removeFromBottom(44);
    const int buttonWidth = bottom.getWidth() / 4;
    importButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(3));
    applyButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(3));
    deleteButton.setBounds(bottom.removeFromLeft(buttonWidth).reduced(3));
    closeButton.setBounds(bottom.reduced(3));
    imageList.setBounds(panel.reduced(2));
}
