#include "PedalboardComponent.h"
#include "FX/EffectRegistry.h"
#include <algorithm>

namespace
{
juce::String effectName(int index)
{
    if (index == 0) return "OVERDRIVE";
    if (index == 1) return "FUZZ";
    return "CHORUS";
}
juce::StringArray parameterIds(int index)
{
    if (index == 0) return { "drive", "tone", "level", "mix" };
    if (index == 1) return { "fuzzDrive", "fuzzTone", "fuzzLevel", "fuzzMix" };
    return { "chorusRate", "chorusDepth", "chorusMix", "chorusFeedback", "chorusTone", "chorusWidth" };
}
juce::StringArray parameterNames(int index)
{
    if (index == 0 || index == 1) return { "DRIVE", "TONE", "LEVEL", "MIX" };
    return { "RATE", "DEPTH", "MIX", "FEEDBACK", "TONE", "WIDTH" };
}
}

GBDVPedalboardComponent::PedalTile::PedalTile(GBDVPedalboardComponent& o, int i)
    : owner(o), effectIndex(i)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

juce::Colour GBDVPedalboardComponent::pedalColour(int id) noexcept
{
    static constexpr std::array<juce::uint32, 8> colours {
        0xffc7353d, 0xffe58b27, 0xff4777bb, 0xff2e9b72,
        0xff8a59bd, 0xffd0c5a5, 0xff34383f, 0xffe3e7ed
    };
    return juce::Colour(colours[static_cast<std::size_t>(juce::jlimit(1, 8, id) - 1)]);
}

void GBDVPedalboardComponent::PedalTile::refresh() { repaint(); }

void GBDVPedalboardComponent::PedalTile::paint(juce::Graphics& g)
{
    const bool active = owner.processorRef.isEffectInChain(effectIndex);
    const bool selected = owner.selectedEffect == effectIndex;
    const auto order = owner.processorRef.getEffectOrder();
    const int position = static_cast<int>(std::find(order.begin(), order.end(), effectIndex) - order.begin()) + 1;
    const auto colour = pedalColour(owner.processorRef.getPedalColorId(effectIndex));
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(b.translated(0, 3), owner.modularRack ? 5.0f : 10.0f);
    g.setGradientFill(juce::ColourGradient(colour.brighter(selected ? 0.48f : 0.22f),
        b.getTopLeft(), colour.darker(0.72f), b.getBottomRight(), false));
    g.fillRoundedRectangle(b, owner.modularRack ? 5.0f : 10.0f);
    g.setColour(selected ? juce::Colour(0xffffd18a) : juce::Colours::white.withAlpha(0.28f));
    g.drawRoundedRectangle(b.reduced(1), owner.modularRack ? 5.0f : 10.0f, selected ? 2.2f : 1.0f);
    g.setColour(juce::Colours::white.withAlpha(active ? 0.98f : 0.42f));
    g.setFont(juce::Font(juce::FontOptions(owner.modularRack ? 11.5f : 13.0f).withStyle("Bold")));
    g.drawFittedText(juce::String(position).paddedLeft('0', 2) + "  " + effectName(effectIndex),
                     getLocalBounds().reduced(8, 8), juce::Justification::centred, 1);
    g.setColour(active ? juce::Colour(0xffa7ffb5) : juce::Colour(0xffffa69b));
    g.fillEllipse(b.getRight() - 15, b.getY() + 9, 6, 6);
    g.setColour(juce::Colours::white.withAlpha(0.72f));
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText(active ? (selected ? "SELECTED  /  ACTIVE" : "IN SIGNAL CHAIN") : "AVAILABLE MODULE",
               getLocalBounds().reduced(5, 2).removeFromBottom(15), juce::Justification::centred, false);
}

void GBDVPedalboardComponent::PedalTile::mouseDown(const juce::MouseEvent&)
{
    owner.selectEffect(effectIndex);
    dragStarted = false;
}

void GBDVPedalboardComponent::PedalTile::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragStarted && e.getDistanceFromDragStart() > 5
        && owner.processorRef.isEffectInChain(effectIndex))
    {
        dragStarted = true;
        owner.startDragging(juce::var(effectIndex), this, juce::Image{}, true);
    }
}

GBDVPedalboardComponent::GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& p)
    : processorRef(p)
{
    sectionTitle.setText("SIGNAL CHAIN", juce::dontSendNotification);
    sectionTitle.setColour(juce::Label::textColourId, juce::Colour(0xfff4e9e9));
    sectionTitle.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(sectionTitle);

    displayLabel.setJustificationType(juce::Justification::centredRight);
    displayLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffbd72));
    displayLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    addAndMakeVisible(displayLabel);

    const auto catalogue = ufx::getEffectCatalogue();
    int itemId = 1, firstAvailable = 0;
    for (const auto& effect : catalogue)
    {
        const auto available = ufx::isEffectAvailable(effect);
        const auto suffix = available ? "  •  READY" :
            (effect.status == ufx::EffectStatus::inDevelopment ? "  •  IN DEVELOPMENT" : "  •  PLANNED");
        librarySelector.addItem(juce::String(effect.name.data()) + suffix, itemId);
        if (available && firstAvailable == 0) firstAvailable = itemId;
        ++itemId;
    }
    if (firstAvailable == 0) firstAvailable = 1;
    librarySelector.setSelectedId(firstAvailable, juce::dontSendNotification);
    librarySelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11151b));
    librarySelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    librarySelector.onChange = [this] { refreshTiles(); };
    addAndMakeVisible(librarySelector);

    addButton.onClick = [this]
    {
        const int index = effectIndexForCatalogueId(librarySelector.getSelectedId());
        if (index >= 0)
        {
            processorRef.setEffectInChain(index, true);
            selectEffect(index);
        }
        refreshTiles();
    };
    addButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff783b42));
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

    colourLabel.setText("MODULE FINISH", juce::dontSendNotification);
    colourLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe6dce0));
    colourLabel.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    addAndMakeVisible(colourLabel);
    const juce::StringArray names { "Crimson", "Amber", "Ocean", "Emerald", "Violet", "Sand", "Graphite", "Pearl" };
    for (int i = 0; i < names.size(); ++i) colourSelector.addItem(names[i], i + 1);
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
    selectEffect(0);
    refreshTiles();
}

int GBDVPedalboardComponent::effectIndexForCatalogueId(int id) noexcept
{
    const auto catalogue = ufx::getEffectCatalogue();
    if (id <= 0 || static_cast<std::size_t>(id) > catalogue.size()) return -1;
    const auto effectId = catalogue[static_cast<std::size_t>(id - 1)].id;
    if (effectId == "fx.drive.overdrive") return 0;
    if (effectId == "fx.drive.fuzz") return 1;
    if (effectId == "fx.mod.chorus") return 2;
    return -1;
}

void GBDVPedalboardComponent::selectEffect(int index)
{
    selectedEffect = juce::jlimit(0, 2, index);
    displayLabel.setText(effectName(selectedEffect) + "  /  EDIT MODULE", juce::dontSendNotification);
    colourSelector.setSelectedId(processorRef.getPedalColorId(selectedEffect), juce::dontSendNotification);
    refreshTiles();
}

juce::RangedAudioParameter* GBDVPedalboardComponent::getSelectedParameter(int index) const noexcept
{
    const auto ids = parameterIds(selectedEffect);
    if (index < 0 || index >= juce::jmin(4, ids.size())) return nullptr;
    return processorRef.getParameterState().getParameter(ids[index]);
}

juce::String GBDVPedalboardComponent::getSelectedParameterName(int index) const
{
    const auto names = parameterNames(selectedEffect);
    return index >= 0 && index < juce::jmin(4, names.size()) ? names[index] : juce::String("--");
}

juce::String GBDVPedalboardComponent::getSelectedEffectName() const { return effectName(selectedEffect); }

void GBDVPedalboardComponent::selectEffectByIndex(int index)
{
    selectEffect(index);
}

void GBDVPedalboardComponent::selectNextEffect(int direction)
{
    const auto order = processorRef.getEffectOrder();
    auto it = std::find(order.begin(), order.end(), selectedEffect);
    int slot = it == order.end() ? 0 : static_cast<int>(it - order.begin());
    slot = (slot + (direction < 0 ? 2 : 1)) % 3;
    selectEffect(order[static_cast<std::size_t>(slot)]);
}

void GBDVPedalboardComponent::setDisplayMode(bool rack)
{
    modularRack = rack;
    repaint();
    for (auto& tile : tiles) if (tile) tile->repaint();
}

void GBDVPedalboardComponent::refreshTiles()
{
    for (std::size_t i = 0; i < tiles.size(); ++i)
        if (tiles[i])
        {
            tiles[i]->setVisible(processorRef.isEffectInChain(static_cast<int>(i)));
            tiles[i]->repaint();
        }
    removeButton.setEnabled(processorRef.isEffectInChain(selectedEffect));
    const int libraryIndex = effectIndexForCatalogueId(librarySelector.getSelectedId());
    addButton.setEnabled(libraryIndex >= 0 && !processorRef.isEffectInChain(libraryIndex));
    resized();
}

bool GBDVPedalboardComponent::isInterestedInDragSource(const SourceDetails& d)
{
    const int index = d.description.toString().getIntValue();
    return d.sourceComponent != nullptr && index >= 0 && index < 3
        && processorRef.isEffectInChain(index);
}

void GBDVPedalboardComponent::itemDropped(const SourceDetails& d)
{
    const int sourceIndex = d.description.toString().getIntValue();
    if (sourceIndex < 0 || sourceIndex > 2) return;
    int targetIndex = sourceIndex;
    for (int i = 0; i < 3; ++i)
        if (tiles[static_cast<std::size_t>(i)]->getBounds().contains(d.localPosition))
            targetIndex = i;
    auto order = processorRef.getEffectOrder();
    auto fromIt = std::find(order.begin(), order.end(), sourceIndex);
    auto toIt = std::find(order.begin(), order.end(), targetIndex);
    if (fromIt == order.end() || toIt == order.end()) return;
    const int from = static_cast<int>(fromIt - order.begin());
    const int to = static_cast<int>(toIt - order.begin());
    if (from < to) std::rotate(order.begin() + from, order.begin() + from + 1, order.begin() + to + 1);
    else if (from > to) std::rotate(order.begin() + to, order.begin() + from, order.begin() + from + 1);
    processorRef.setEffectOrder(order);
    refreshTiles();
}

void GBDVPedalboardComponent::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2);
    const auto top = modularRack ? juce::Colour(0xff252b35) : juce::Colour(0xff171b22);
    const auto bottom = modularRack ? juce::Colour(0xff10151e) : juce::Colour(0xff080b10);
    g.setGradientFill(juce::ColourGradient(top, b.getTopLeft(), bottom, b.getBottomRight(), false));
    g.fillRoundedRectangle(b, modularRack ? 7.0f : 13.0f);
    g.setColour(juce::Colour(0xffff786e).withAlpha(0.62f));
    g.drawRoundedRectangle(b, modularRack ? 7.0f : 13.0f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.035f));
    for (float y = b.getY() + 4; y < b.getBottom(); y += 5)
        g.drawLine(b.getX() + 4, y, b.getRight() - 4, y, 0.5f);
}

void GBDVPedalboardComponent::resized()
{
    auto area = getLocalBounds().reduced(14, 10);
    auto top = area.removeFromTop(25);
    sectionTitle.setBounds(top.removeFromLeft(190));
    displayLabel.setBounds(top);
    area.removeFromTop(5);
    auto row = area.removeFromTop(juce::jmin(92, area.getHeight() / 2));
    const auto order = processorRef.getEffectOrder();
    int activeCount = 0;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect)) ++activeCount;
    const int gap = 12;
    const int width = activeCount > 0 ? (row.getWidth() - gap * (activeCount - 1)) / activeCount : 0;
    int visibleSlot = 0;
    for (const int effect : order)
    {
        auto& tile = tiles[static_cast<std::size_t>(effect)];
        if (processorRef.isEffectInChain(effect))
        {
            tile->setVisible(true);
            tile->setBounds(row.removeFromLeft(width).reduced(2, 1));
            ++visibleSlot;
            if (visibleSlot < activeCount) row.removeFromLeft(gap);
        }
        else
        {
            tile->setVisible(false);
            tile->setBounds({});
        }
    }
    area.removeFromTop(10);
    auto controls = area.removeFromTop(30);
    librarySelector.setBounds(controls.removeFromLeft(juce::jmin(310, controls.getWidth() / 2)).reduced(2));
    addButton.setBounds(controls.removeFromLeft(112).reduced(2));
    removeButton.setBounds(controls.removeFromLeft(82).reduced(2));
    colourLabel.setBounds(controls.removeFromLeft(92));
    colourSelector.setBounds(controls.removeFromLeft(120).reduced(2));
}
