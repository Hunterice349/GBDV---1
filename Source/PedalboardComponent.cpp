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

const char* screenCaptionForSkin(int skin) noexcept
{
    switch (skin)
    {
        case 1: return "INDUSTRIAL METAL  /  FORGED SIGNAL";
        case 2: return "DARKWAVE  /  NEON EMBER";
        case 3: return "DREAMCORE  /  SOFT FOCUS";
        case 4: return "VAPORWAVE  /  RETRO DIGITAL";
        case 5: return "GOTHIC ROCK  /  ROSE & SHADOW";
        case 6: return "PUNK  /  DIY STATIC";
        case 7: return "SKATE UNDERGROUND  /  RAW MOTION";
        case 8: return "WITCH HOUSE  /  OCCULT RITUAL";
        default: return "SIGNAL LAB  /  GBDV-1";
    }
}

void drawScreenMotif(juce::Graphics& g, juce::Rectangle<float> area,
                     int skin, juce::Colour accent)
{
    const auto cx = area.getCentreX();
    const auto cy = area.getCentreY();
    const auto faint = accent.withAlpha(0.42f);

    if (skin == 5 || skin == 8) // Gothic roses / occult geometry
    {
        const float radius = skin == 5 ? 7.0f : 5.5f;
        g.setColour(faint);
        g.drawLine(cx, cy + 10.0f, cx - 3.0f, area.getBottom() - 2.0f, 1.4f);
        g.drawLine(cx - 2.0f, cy + 17.0f, cx - 12.0f, cy + 12.0f, 1.1f);
        g.drawLine(cx - 2.0f, cy + 20.0f, cx + 9.0f, cy + 15.0f, 1.1f);
        for (int petal = 0; petal < 5; ++petal)
        {
            const float angle = juce::MathConstants<float>::twoPi
                * static_cast<float>(petal) / 5.0f;
            const float px = cx + std::sin(angle) * radius * 0.72f;
            const float py = cy + std::cos(angle) * radius * 0.72f;
            g.drawEllipse(px - radius * 0.58f, py - radius * 0.58f,
                          radius * 1.16f, radius * 1.16f, 1.2f);
        }
        g.drawEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f, 1.2f);
        if (skin == 8)
        {
            juce::Path sigil;
            sigil.startNewSubPath(cx, cy - 18.0f);
            sigil.lineTo(cx - 15.0f, cy + 12.0f);
            sigil.lineTo(cx + 15.0f, cy + 12.0f);
            sigil.closeSubPath();
            g.strokePath(sigil, juce::PathStrokeType(1.0f));
            g.drawEllipse(cx - 20.0f, cy - 20.0f, 40.0f, 40.0f, 0.9f);
        }
    }
    else if (skin == 6) // Punk mohawk and anarchy-inspired A
    {
        juce::Path crest;
        crest.startNewSubPath(cx - 18.0f, cy + 16.0f);
        crest.lineTo(cx - 7.0f, cy - 18.0f);
        crest.lineTo(cx + 1.0f, cy + 16.0f);
        crest.closeSubPath();
        g.setColour(faint);
        g.strokePath(crest, juce::PathStrokeType(1.6f));
        juce::Path mark;
        mark.startNewSubPath(cx + 4.0f, cy + 15.0f);
        mark.lineTo(cx + 15.0f, cy - 14.0f);
        mark.lineTo(cx + 26.0f, cy + 15.0f);
        mark.startNewSubPath(cx + 9.0f, cy + 4.0f);
        mark.lineTo(cx + 21.0f, cy + 4.0f);
        g.strokePath(mark, juce::PathStrokeType(1.8f));
        g.drawEllipse(cx + 1.0f, cy - 18.0f, 29.0f, 37.0f, 0.9f);
    }
    else if (skin == 3) // Dreamcore stars
    {
        g.setColour(faint);
        for (int i = 0; i < 4; ++i)
        {
            const float x = cx + static_cast<float>((i % 2) * 22 - 11);
            const float y = cy + static_cast<float>((i / 2) * 20 - 10);
            g.drawLine(x - 5.0f, y, x + 5.0f, y, 1.0f);
            g.drawLine(x, y - 5.0f, x, y + 5.0f, 1.0f);
            g.drawEllipse(x - 2.0f, y - 2.0f, 4.0f, 4.0f, 0.8f);
        }
    }
    else if (skin == 4) // Vaporwave / digital grid
    {
        g.setColour(faint);
        for (int i = -2; i <= 2; ++i)
        {
            const float x = cx + static_cast<float>(i) * 9.0f;
            g.drawLine(x, cy - 18.0f, x, cy + 18.0f, 0.8f);
        }
        for (int i = 0; i < 4; ++i)
        {
            const float y = cy - 12.0f + static_cast<float>(i) * 8.0f;
            g.drawLine(cx - 20.0f, y, cx + 20.0f, y, 0.8f);
        }
        g.drawEllipse(cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, 1.0f);
    }
    else // industrial / darkwave / skate: signal bars and bolts
    {
        g.setColour(faint);
        for (int i = 0; i < 5; ++i)
        {
            const float x = cx - 18.0f + static_cast<float>(i) * 9.0f;
            const float height = 8.0f + static_cast<float>((i * 7) % 17);
            g.fillRoundedRectangle(x, cy + 13.0f - height, 3.0f, height, 1.0f);
        }
        g.drawEllipse(cx - 22.0f, cy - 22.0f, 44.0f, 44.0f, 0.9f);
    }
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
    const float radius = owner.modularRack ? 5.0f : 10.0f;
    if (selected)
    {
        g.setColour(colour.withAlpha(0.16f));
        g.fillRoundedRectangle(b.expanded(5.0f), radius + 5.0f);
    }
    g.setColour(juce::Colours::black.withAlpha(0.62f));
    g.fillRoundedRectangle(b.translated(0, 5), radius);
    g.setGradientFill(juce::ColourGradient(colour.brighter(selected ? 0.62f : 0.34f),
        b.getTopLeft(), colour.darker(0.78f), b.getBottomRight(), false));
    g.fillRoundedRectangle(b, radius);
    g.setColour(juce::Colours::white.withAlpha(0.25f));
    g.drawLine(b.getX()+radius, b.getY()+1.0f, b.getRight()-radius, b.getY()+1.0f, 1.2f);
    g.setColour(selected ? juce::Colour(0xffffd8a2) : juce::Colours::white.withAlpha(0.24f));
    g.drawRoundedRectangle(b.reduced(1), radius, selected ? 2.3f : 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.30f));
    g.drawRoundedRectangle(b.reduced(3), juce::jmax(2.0f, radius-2.0f), 0.8f);
    g.setColour(juce::Colours::white.withAlpha(active ? 0.98f : 0.42f));
    g.setFont(juce::Font(juce::FontOptions(owner.modularRack ? 11.5f : 13.0f).withStyle("Bold")));
    g.drawFittedText(juce::String(position).paddedLeft('0', 2) + "  " + effectName(effectIndex),
                     getLocalBounds().reduced(8, 8), juce::Justification::centred, 1);
    const auto led = active ? juce::Colour(0xff8dffbd) : juce::Colour(0xffff8c86);
    g.setColour(led.withAlpha(active ? 0.18f : 0.10f));
    g.fillEllipse(b.getRight()-19, b.getY()+5, 14, 14);
    g.setColour(led);
    g.fillEllipse(b.getRight() - 15, b.getY() + 9, 6, 6);
    g.setColour(juce::Colours::white.withAlpha(0.58f));
    g.drawEllipse(b.getRight() - 15, b.getY() + 9, 6, 6, 0.7f);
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

    librarySearch.setTextToShowWhenEmpty("SEARCH EFFECTS  /  e.g. fuzz, delay, space", juce::Colour(0xff8d8798));
    librarySearch.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff11101a));
    librarySearch.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    librarySearch.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff6f4a91));
    librarySearch.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffbd83ff));
    librarySearch.onTextChange = [this] { rebuildLibrary(); };
    addAndMakeVisible(librarySearch);

    categorySelector.addItem("ALL CATEGORIES", 1);
    categorySelector.addItem("DRIVE", 2);
    categorySelector.addItem("AMP / CAB", 3);
    categorySelector.addItem("MODULATION", 4);
    categorySelector.addItem("TIME / SPACE", 5);
    categorySelector.addItem("DYNAMICS", 6);
    categorySelector.addItem("STEREO", 7);
    categorySelector.addItem("VOCAL", 8);
    categorySelector.addItem("RESTORATION", 9);
    categorySelector.setSelectedId(1, juce::dontSendNotification);
    categorySelector.onChange = [this] { rebuildLibrary(); };
    addAndMakeVisible(categorySelector);

    librarySelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11101a));
    librarySelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    librarySelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff6f4a91));
    librarySelector.onChange = [this] { updateLibraryStatus(); refreshTiles(); };
    addAndMakeVisible(librarySelector);
    libraryStatus.setColour(juce::Label::textColourId, juce::Colour(0xffc6b3db));
    libraryStatus.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    libraryStatus.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(libraryStatus);
    rebuildLibrary();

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
    addButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff65418a));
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
    if (index < 0 || index >= juce::jmin(6, ids.size())) return nullptr;
    return processorRef.getParameterState().getParameter(ids[index]);
}

juce::String GBDVPedalboardComponent::getSelectedParameterName(int index) const
{
    const auto names = parameterNames(selectedEffect);
    return index >= 0 && index < juce::jmin(6, names.size()) ? names[index] : juce::String("--");
}

juce::String GBDVPedalboardComponent::getSelectedEffectName() const { return effectName(selectedEffect); }

void GBDVPedalboardComponent::selectEffectByIndex(int index)
{
    selectEffect(index);
}

void GBDVPedalboardComponent::selectNextEffect(int direction)
{
    const auto order = processorRef.getEffectOrder();
    std::array<int, 3> active {};
    int count = 0;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect))
            active[static_cast<std::size_t>(count++)] = effect;
    if (count == 0)
    {
        selectEffect(0);
        return;
    }
    auto it = std::find(active.begin(), active.begin() + count, selectedEffect);
    int slot = it == active.begin() + count ? 0 : static_cast<int>(it - active.begin());
    slot = (slot + (direction < 0 ? count - 1 : 1)) % count;
    selectEffect(active[static_cast<std::size_t>(slot)]);
}

void GBDVPedalboardComponent::setDisplayMode(bool rack)
{
    modularRack = rack;
    repaint();
    for (auto& tile : tiles) if (tile) tile->repaint();
}

void GBDVPedalboardComponent::rebuildLibrary()
{
    const auto catalogue = ufx::getEffectCatalogue();
    std::array<const ufx::EffectDescriptor*, 14> matches {};
    const auto query = librarySearch.getText().trim().toStdString();
    const auto count = ufx::searchEffects(query, matches);
    const int category = categorySelector.getSelectedId();
    const int previousSelection = librarySelector.getSelectedId();
    librarySelector.clear(juce::dontSendNotification);
    int firstItem = 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto* effect = matches[i];
        if (effect == nullptr) continue;
        const auto cat = juce::String(effect->category.data());
        const bool categoryMatches = category == 1
            || (category == 2 && cat == "Drive")
            || (category == 3 && cat == "Amp & Cabinet")
            || (category == 4 && cat == "Modulation")
            || (category == 5 && cat == "Time & Space")
            || (category == 6 && cat == "Dynamics")
            || (category == 7 && cat == "Stereo")
            || (category == 8 && cat == "Vocal")
            || (category == 9 && cat == "Restoration");
        if (!categoryMatches) continue;
        const auto catalogueIndex = static_cast<int>(effect - catalogue.data());
        const auto status = ufx::isEffectAvailable(*effect) ? "  •  READY"
            : (effect->status == ufx::EffectStatus::inDevelopment ? "  •  IN DEV" : "  •  PLANNED");
        librarySelector.addItem(juce::String(effect->name.data()) + status, catalogueIndex + 1);
        if (firstItem == 0) firstItem = catalogueIndex + 1;
    }
    const bool previousStillVisible = librarySelector.indexOfItemId(previousSelection) >= 0;
    librarySelector.setSelectedId(previousStillVisible ? previousSelection : firstItem,
                                  juce::dontSendNotification);
    updateLibraryStatus();
}

void GBDVPedalboardComponent::updateLibraryStatus()
{
    const int catalogueId = librarySelector.getSelectedId();
    const int index = effectIndexForCatalogueId(catalogueId);
    if (index >= 0)
        libraryStatus.setText("READY  /  CLICK ADD FX TO INSERT", juce::dontSendNotification);
    else if (catalogueId > 0)
        libraryStatus.setText("COMING SOON  /  DSP NOT AVAILABLE YET", juce::dontSendNotification);
    else
        libraryStatus.setText("NO MATCHES  /  TRY ANOTHER SEARCH", juce::dontSendNotification);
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
    const int skin = processorRef.getUiSkinId();
    const auto accent = skin == 1 ? juce::Colour(0xffc3cbd3)
        : skin == 3 ? juce::Colour(0xffb77aff)
        : skin == 4 ? juce::Colour(0xff70e5ac)
        : skin == 5 ? juce::Colour(0xffff3658)
        : skin == 6 ? juce::Colour(0xffffd34e)
        : skin == 7 ? juce::Colour(0xff49d8e8)
        : skin == 8 ? juce::Colour(0xffd6a56c)
        : juce::Colour(0xffff786e);
    const auto top = modularRack ? juce::Colour(0xff252333)
        : skin == 3 ? juce::Colour(0xff241333)
        : skin == 5 ? juce::Colour(0xff28101a)
        : skin == 6 ? juce::Colour(0xff302020)
        : skin == 7 ? juce::Colour(0xff10252d)
        : skin == 8 ? juce::Colour(0xff282117)
        : juce::Colour(0xff171b22);
    const auto bottom = modularRack ? juce::Colour(0xff0d1019)
        : skin == 5 ? juce::Colour(0xff090609)
        : skin == 6 ? juce::Colour(0xff120b0b)
        : skin == 7 ? juce::Colour(0xff071014)
        : skin == 8 ? juce::Colour(0xff0c0a08)
        : juce::Colour(0xff080b10);
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillRoundedRectangle(b.translated(0, 4), modularRack ? 7.0f : 13.0f);
    g.setGradientFill(juce::ColourGradient(top.brighter(0.12f), b.getTopLeft(), bottom, b.getBottomRight(), false));
    g.fillRoundedRectangle(b, modularRack ? 7.0f : 13.0f);
    g.setColour(juce::Colours::white.withAlpha(0.12f));
    g.drawRoundedRectangle(b.reduced(1.0f), modularRack ? 6.0f : 12.0f, 1.0f);
    g.setColour(accent.withAlpha(0.68f));
    g.drawRoundedRectangle(b, modularRack ? 7.0f : 13.0f, 1.3f);
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    for (float y = b.getY() + 4; y < b.getBottom(); y += 5)
        g.drawLine(b.getX() + 4, y, b.getRight() - 4, y, 0.5f);

    // A compact genre identity strip turns the signal-chain panel into a
    // skin-aware display without changing its layout or audio/host state.
    const auto footer = juce::Rectangle<float>(
        b.getX() + 12.0f, b.getBottom() - 39.0f,
        juce::jmax(80.0f, b.getWidth() - 24.0f), 27.0f);
    g.setColour(juce::Colours::black.withAlpha(0.28f));
    g.fillRoundedRectangle(footer, 5.0f);
    g.setColour(accent.withAlpha(0.24f));
    g.drawRoundedRectangle(footer, 5.0f, 0.8f);
    g.setColour(accent.withAlpha(0.88f));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(screenCaptionForSkin(skin),
               footer.withWidth(footer.getWidth() - 66.0f).reduced(8.0f, 0.0f),
               juce::Justification::centredLeft, false);

    const auto motifArea = juce::Rectangle<float>(
        footer.getRight() - 52.0f, footer.getY() - 5.0f, 42.0f, 34.0f);
    drawScreenMotif(g, motifArea, skin, accent);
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
    area.removeFromTop(7);
    auto searchRow = area.removeFromTop(27);
    librarySearch.setBounds(searchRow.removeFromLeft(juce::jmin(280, searchRow.getWidth() / 2)).reduced(2));
    categorySelector.setBounds(searchRow.removeFromLeft(148).reduced(2));
    librarySelector.setBounds(searchRow.reduced(2));
    area.removeFromTop(1);
    auto actionRow = area.removeFromTop(26);
    addButton.setBounds(actionRow.removeFromLeft(112).reduced(2));
    removeButton.setBounds(actionRow.removeFromLeft(82).reduced(2));
    colourLabel.setBounds(actionRow.removeFromLeft(92));
    colourSelector.setBounds(actionRow.removeFromLeft(120).reduced(2));
    libraryStatus.setBounds(actionRow.reduced(4, 0));
}
