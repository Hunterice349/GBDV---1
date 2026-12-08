#include "PedalboardComponent.h"
#include "FX/EffectRegistry.h"

#include <algorithm>
#include <cmath>

namespace
{
const juce::StringArray parameterIdsForEffect(int effectIndex)
{
    if (effectIndex == 0) return { "drive", "tone", "level", "mix" };
    if (effectIndex == 1) return { "fuzzDrive", "fuzzTone", "fuzzLevel", "fuzzMix" };
    return { "chorusRate", "chorusDepth", "chorusMix", "chorusFeedback", "chorusTone", "chorusWidth" };
}

const juce::StringArray parameterNamesForEffect(int effectIndex)
{
    if (effectIndex == 0) return { "DRIVE", "TONE", "LEVEL", "MIX" };
    if (effectIndex == 1) return { "DRIVE", "TONE", "LEVEL", "MIX" };
    return { "RATE", "DEPTH", "MIX", "FEEDBACK", "TONE", "WIDTH" };
}
}

GBDVPedalboardComponent::PedalTile::PedalTile(GBDVPedalboardComponent& componentOwner, int index)
    : owner(componentOwner), effectIndex(index)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

juce::Colour GBDVPedalboardComponent::pedalColour(int colourId) noexcept
{
    static constexpr std::array<juce::uint32, 8> colours {
        0xffc7353d, 0xffe58b27, 0xff4777bb, 0xff2e9b72,
        0xff8a59bd, 0xffd0c5a5, 0xff34383f, 0xffe3e7ed
    };
    return juce::Colour(colours[static_cast<std::size_t>(juce::jlimit(1, 8, colourId) - 1)]);
}

void GBDVPedalboardComponent::PedalTile::refresh()
{
    repaint();
}

void GBDVPedalboardComponent::PedalTile::paint(juce::Graphics& g)
{
    const auto active = owner.processorRef.isEffectInChain(effectIndex);
    const auto order = owner.processorRef.getEffectOrder();
    const auto position = static_cast<int>(std::find(order.begin(), order.end(), effectIndex) - order.begin()) + 1;
    const auto colour = pedalColour(owner.processorRef.getPedalColorId(effectIndex));
    auto bounds = getLocalBounds().toFloat().reduced(3.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(bounds.translated(0.0f, 3.0f), 8.0f);
    g.setGradientFill(juce::ColourGradient(colour.brighter(0.30f), bounds.getTopLeft(),
                                           colour.darker(0.72f), bounds.getBottomRight(), false));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(juce::Colours::white.withAlpha(0.22f));
    g.drawRoundedRectangle(bounds.reduced(1.0f), 8.0f, 1.0f);
    for (float x = bounds.getX() + 8.0f; x < bounds.getRight() - 4.0f; x += 13.0f)
    {
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.drawLine(x, bounds.getY() + 5.0f, x + 7.0f, bounds.getBottom() - 5.0f, 0.7f);
    }
    const auto name = effectIndex == 0 ? "OVERDRIVE" : (effectIndex == 1 ? "FUZZ" : "CHORUS");
    g.setColour(juce::Colours::white.withAlpha(active ? 0.98f : 0.45f));
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawFittedText(juce::String(position).paddedLeft('0', 2) + "  " + name,
                     getLocalBounds().reduced(10, 5), juce::Justification::centred, 1);
    g.setColour(active ? juce::Colour(0xff9dffb0) : juce::Colour(0xffffb0a0));
    g.fillEllipse(bounds.getRight() - 14.0f, bounds.getY() + 8.0f, 6.0f, 6.0f);
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText(active ? "IN CHAIN" : "IN LIBRARY", getLocalBounds().reduced(5, 2).removeFromBottom(13),
               juce::Justification::centred, false);
}

void GBDVPedalboardComponent::PedalTile::mouseDown(const juce::MouseEvent&)
{
    owner.selectEffect(effectIndex);
    dragStarted = false;
}

void GBDVPedalboardComponent::PedalTile::mouseDrag(const juce::MouseEvent& event)
{
    if (!dragStarted && event.getDistanceFromDragStart() > 5
        && owner.processorRef.isEffectInChain(effectIndex))
    {
        dragStarted = true;
        owner.startDragging(juce::var(effectIndex), this, juce::Image{}, true);
    }
}

GBDVPedalboardComponent::GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& processor)
    : processorRef(processor)
{
    sectionTitle.setText("FX LIBRARY  /  PEDALBOARD", juce::dontSendNotification);
    sectionTitle.setColour(juce::Label::textColourId, juce::Colour(0xfff4e9e9));
    sectionTitle.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
    addAndMakeVisible(sectionTitle);

    displayLabel.setJustificationType(juce::Justification::centredLeft);
    displayLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffbd72));
    displayLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    addAndMakeVisible(displayLabel);

    const auto catalogue = ufx::getEffectCatalogue();
    int itemId = 1;
    int firstAvailable = 1;
    for (const auto& effect : catalogue)
    {
        const auto available = ufx::isEffectAvailable(effect);
        const auto suffix = available ? "  /  READY" :
            (effect.status == ufx::EffectStatus::inDevelopment ? "  /  IN DEVELOPMENT" : "  /  PLANNED");
        librarySelector.addItem(juce::String(effect.name.data()) + suffix, itemId);
        if (available && firstAvailable == 1) firstAvailable = itemId;
        ++itemId;
    }
    librarySelector.setSelectedId(firstAvailable, juce::dontSendNotification);
    librarySelector.onChange = [this]
    {
        const auto index = effectIndexForCatalogueId(librarySelector.getSelectedId());
        addButton.setEnabled(index >= 0 && !processorRef.isEffectInChain(index));
    };
    librarySelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff17191e));
    librarySelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible(librarySelector);

    addButton.onClick = [this]
    {
        const auto index = effectIndexForCatalogueId(librarySelector.getSelectedId());
        if (index >= 0)
        {
            processorRef.setEffectInChain(index, true);
            selectEffect(index);
            refreshTiles();
        }
    };
    addButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff69323a));
    addButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(addButton);

    removeButton.onClick = [this]
    {
        processorRef.setEffectInChain(selectedEffect, false);
        refreshTiles();
    };
    removeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff343238));
    removeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(removeButton);

    colourLabel.setText("PEDAL FINISH", juce::dontSendNotification);
    colourLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe6dce0));
    colourLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    addAndMakeVisible(colourLabel);
    const juce::StringArray colourNames { "Crimson", "Amber", "Ocean", "Emerald",
                                          "Violet", "Sand", "Graphite", "Pearl" };
    for (int i = 0; i < colourNames.size(); ++i) colourSelector.addItem(colourNames[i], i + 1);
    colourSelector.onChange = [this]
    {
        processorRef.setPedalColorId(selectedEffect, colourSelector.getSelectedId());
        refreshTiles();
    };
    addAndMakeVisible(colourSelector);

    for (int i = 0; i < 3; ++i)
    {
        tiles[static_cast<std::size_t>(i)] = std::make_unique<PedalTile>(*this, i);
        addAndMakeVisible(*tiles[static_cast<std::size_t>(i)]);
    }

    for (int i = 0; i < 10; ++i)
    {
        auto& label = universalLabels[static_cast<std::size_t>(i)];
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffeee6e8));
        label.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        addAndMakeVisible(label);

        auto& slider = universalSliders[static_cast<std::size_t>(i)];
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
        slider.setRange(0.0, 1.0, 0.0001);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffff8c73));
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff494047));
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff17171b));
        slider.onValueChange = [this, i]
        {
            if (auto* parameter = mappedParameters[static_cast<std::size_t>(i)])
                parameter->setValueNotifyingHost(static_cast<float>(
                    universalSliders[static_cast<std::size_t>(i)].getValue()));
        };
        addAndMakeVisible(slider);
    }

    selectEffect(0);
    refreshTiles();
}

int GBDVPedalboardComponent::effectIndexForCatalogueId(int catalogueId) noexcept
{
    const auto catalogue = ufx::getEffectCatalogue();
    if (catalogueId <= 0 || static_cast<std::size_t>(catalogueId) > catalogue.size()) return -1;
    const auto id = catalogue[static_cast<std::size_t>(catalogueId - 1)].id;
    if (id == "fx.drive.overdrive") return 0;
    if (id == "fx.drive.fuzz") return 1;
    if (id == "fx.mod.chorus") return 2;
    return -1;
}

void GBDVPedalboardComponent::selectEffect(int effectIndex)
{
    selectedEffect = juce::jlimit(0, 2, effectIndex);
    const auto name = selectedEffect == 0 ? "OVERDRIVE" : (selectedEffect == 1 ? "FUZZ" : "CHORUS");
    displayLabel.setText("DISPLAY  /  " + juce::String(name) + "  /  10 UNIVERSAL ENCODERS",
                         juce::dontSendNotification);
    colourSelector.setSelectedId(processorRef.getPedalColorId(selectedEffect),
                                  juce::dontSendNotification);
    mapUniversalControls();
    refreshTiles();
}

void GBDVPedalboardComponent::mapUniversalControls()
{
    const auto ids = parameterIdsForEffect(selectedEffect);
    const auto names = parameterNamesForEffect(selectedEffect);
    auto& state = processorRef.getParameterState();
    for (int i = 0; i < 10; ++i)
    {
        auto* parameter = i < ids.size() ? state.getParameter(ids[i]) : nullptr;
        mappedParameters[static_cast<std::size_t>(i)] = parameter;
        auto& label = universalLabels[static_cast<std::size_t>(i)];
        auto& slider = universalSliders[static_cast<std::size_t>(i)];
        if (parameter != nullptr)
        {
            label.setText(i < names.size() ? names[i] : juce::String("PARAM"), juce::dontSendNotification);
            slider.setEnabled(true);
            slider.setValue(parameter->getValue(), juce::dontSendNotification);
            slider.textFromValueFunction = [parameter](double value)
            {
                return parameter->getText(static_cast<float>(value), 5);
            };
        }
        else
        {
            label.setText("--", juce::dontSendNotification);
            slider.setEnabled(false);
            slider.setValue(0.0, juce::dontSendNotification);
            slider.textFromValueFunction = [](double) { return juce::String(); };
        }
    }
}

void GBDVPedalboardComponent::refreshTiles()
{
    for (auto& tile : tiles) if (tile) tile->refresh();
    removeButton.setEnabled(processorRef.isEffectInChain(selectedEffect));
    const auto libraryIndex = effectIndexForCatalogueId(librarySelector.getSelectedId());
    addButton.setEnabled(libraryIndex >= 0 && !processorRef.isEffectInChain(libraryIndex));
    resized();
}

bool GBDVPedalboardComponent::isInterestedInDragSource(const SourceDetails& details)
{
    const auto index = details.description.toString().getIntValue();
    return details.sourceComponent != nullptr && index >= 0 && index < 3
        && processorRef.isEffectInChain(index);
}

void GBDVPedalboardComponent::itemDropped(const SourceDetails& details)
{
    const auto sourceIndex = details.description.toString().getIntValue();
    if (sourceIndex < 0 || sourceIndex > 2) return;
    int targetIndex = sourceIndex;
    for (int i = 0; i < 3; ++i)
        if (tiles[static_cast<std::size_t>(i)]->getBounds().contains(details.localPosition))
            targetIndex = i;
    auto order = processorRef.getEffectOrder();
    auto sourceIt = std::find(order.begin(), order.end(), sourceIndex);
    auto targetIt = std::find(order.begin(), order.end(), targetIndex);
    if (sourceIt == order.end() || targetIt == order.end()) return;
    const auto value = *sourceIt;
    const auto from = static_cast<int>(sourceIt - order.begin());
    const auto to = static_cast<int>(targetIt - order.begin());
    if (from < to)
        std::rotate(order.begin() + from, order.begin() + from + 1, order.begin() + to + 1);
    else if (from > to)
        std::rotate(order.begin() + to, order.begin() + from, order.begin() + from + 1);
    juce::ignoreUnused(value);
    processorRef.setEffectOrder(order);
    refreshTiles();
}

void GBDVPedalboardComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff292027), bounds.getTopLeft(),
                                           juce::Colour(0xff111216), bounds.getBottomRight(), false));
    g.fillRoundedRectangle(bounds, 12.0f);
    g.setColour(juce::Colour(0xffff685f).withAlpha(0.50f));
    g.drawRoundedRectangle(bounds, 12.0f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.035f));
    for (float y = bounds.getY() + 4.0f; y < bounds.getBottom(); y += 5.0f)
        g.drawLine(bounds.getX() + 4.0f, y, bounds.getRight() - 4.0f, y, 0.5f);
}

void GBDVPedalboardComponent::resized()
{
    auto area = getLocalBounds().reduced(12, 8);
    auto top = area.removeFromTop(28);
    sectionTitle.setBounds(top.removeFromLeft(205));
    librarySelector.setBounds(top.removeFromLeft(250).reduced(2));
    addButton.setBounds(top.removeFromLeft(112).reduced(2));
    removeButton.setBounds(top.removeFromLeft(78).reduced(2));
    colourLabel.setBounds(top.removeFromLeft(85));
    colourSelector.setBounds(top.removeFromLeft(118).reduced(2));
    displayLabel.setBounds(top);

    auto pedalRow = area.removeFromTop(58);
    const auto pedalGap = 9;
    const auto pedalWidth = (pedalRow.getWidth() - pedalGap * 2) / 3;
    const auto order = processorRef.getEffectOrder();
    for (int slot = 0; slot < 3; ++slot)
    {
        const auto effectIndex = order[static_cast<std::size_t>(slot)];
        tiles[static_cast<std::size_t>(effectIndex)]->setBounds(
            pedalRow.removeFromLeft(pedalWidth).reduced(2, 1));
        if (slot < 2) pedalRow.removeFromLeft(pedalGap);
    }

    area.removeFromTop(2);
    const auto columnWidth = area.getWidth() / 10;
    for (int i = 0; i < 10; ++i)
    {
        auto column = area.removeFromLeft(columnWidth);
        universalLabels[static_cast<std::size_t>(i)].setBounds(column.removeFromTop(18));
        universalSliders[static_cast<std::size_t>(i)].setBounds(column.reduced(1, 0));
    }
}
