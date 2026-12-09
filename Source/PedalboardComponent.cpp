#include "PedalboardComponent.h"
#include "FX/EffectRegistry.h"
#include "EffectOrder.h"
#include <algorithm>
#include <cmath>
#include <limits>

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
void drawSkinGlyph(juce::Graphics& g, juce::Rectangle<float> tile, int skin,
                   juce::Colour accent)
{
    const float cx = tile.getX() + 19.0f;
    const float cy = tile.getY() + 19.0f;
    g.setColour(juce::Colours::black.withAlpha(0.28f));
    g.fillEllipse(cx - 12.0f, cy - 12.0f, 24.0f, 24.0f);
    g.setColour(accent.withAlpha(0.58f));
    g.drawEllipse(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 1.0f);
    g.setColour(accent.withAlpha(0.88f));

    if (skin == 1) // machined steel: six-tooth gear
    {
        g.drawEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.5f);
        g.drawEllipse(cx - 2.0f, cy - 2.0f, 4.0f, 4.0f, 1.0f);
        for (int i = 0; i < 6; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 6.0f;
            g.drawLine(cx + std::cos(a) * 6.0f, cy + std::sin(a) * 6.0f,
                       cx + std::cos(a) * 9.0f, cy + std::sin(a) * 9.0f, 1.5f);
        }
    }
    else if (skin == 2) // neon ember: flame bolt
    {
        juce::Path flame;
        flame.startNewSubPath(cx + 1.0f, cy - 9.0f);
        flame.lineTo(cx + 6.0f, cy - 2.0f);
        flame.lineTo(cx + 2.0f, cy - 1.0f);
        flame.lineTo(cx + 4.0f, cy + 7.0f);
        flame.lineTo(cx - 5.0f, cy + 1.0f);
        flame.lineTo(cx - 1.0f, cy - 2.0f);
        flame.closeSubPath();
        g.strokePath(flame, juce::PathStrokeType(1.7f));
    }
    else if (skin == 3) // aurora: orbital planet
    {
        g.drawEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.4f);
        juce::Path orbit;
        orbit.addEllipse(cx - 10.0f, cy - 4.0f, 20.0f, 8.0f);
        orbit.applyTransform(juce::AffineTransform::rotation(-0.55f, cx, cy));
        g.strokePath(orbit, juce::PathStrokeType(1.2f));
        g.fillEllipse(cx + 6.0f, cy - 5.0f, 3.0f, 3.0f);
    }
    else if (skin == 4) // cyber pulse: processor chip
    {
        g.drawRoundedRectangle(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.0f, 1.2f);
        for (int i = -1; i <= 1; ++i)
        {
            const float d = static_cast<float>(i) * 4.0f;
            g.drawLine(cx - 8.0f, cy + d, cx - 5.0f, cy + d, 1.0f);
            g.drawLine(cx + 5.0f, cy + d, cx + 8.0f, cy + d, 1.0f);
            g.drawLine(cx + d, cy - 8.0f, cx + d, cy - 5.0f, 1.0f);
            g.drawLine(cx + d, cy + 5.0f, cx + d, cy + 8.0f, 1.0f);
        }
    }
    else if (skin == 5) // gothic street: pointed arch
    {
        juce::Path arch;
        arch.startNewSubPath(cx - 7.0f, cy + 8.0f);
        arch.lineTo(cx - 7.0f, cy - 1.0f);
        arch.quadraticTo(cx, cy - 12.0f, cx + 7.0f, cy - 1.0f);
        arch.lineTo(cx + 7.0f, cy + 8.0f);
        arch.closeSubPath();
        g.strokePath(arch, juce::PathStrokeType(1.5f));
        g.drawLine(cx, cy - 5.0f, cx, cy + 7.0f, 1.0f);
    }
    else if (skin == 6) // punk riot: jagged star
    {
        juce::Path star;
        for (int i = 0; i < 10; ++i)
        {
            const float a = -juce::MathConstants<float>::halfPi
                + juce::MathConstants<float>::pi * static_cast<float>(i) / 5.0f;
            const float rr = (i % 2 == 0) ? 9.0f : 4.0f;
            const juce::Point<float> p(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
            if (i == 0) star.startNewSubPath(p); else star.lineTo(p);
        }
        star.closeSubPath();
        g.strokePath(star, juce::PathStrokeType(1.5f));
    }
    else if (skin == 7) // skate underground: wheel and axle
    {
        g.drawEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 1.6f);
        g.drawEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f, 1.2f);
        g.drawLine(cx - 9.0f, cy, cx + 9.0f, cy, 1.0f);
    }
    else if (skin == 8) // doom ritual: engraved rune
    {
        juce::Path rune;
        rune.startNewSubPath(cx, cy - 9.0f);
        rune.lineTo(cx + 7.0f, cy + 7.0f);
        rune.lineTo(cx, cy + 3.0f);
        rune.lineTo(cx - 7.0f, cy + 7.0f);
        rune.closeSubPath();
        g.strokePath(rune, juce::PathStrokeType(1.5f));
        g.drawLine(cx, cy - 4.0f, cx, cy + 7.0f, 1.0f);
    }
    else if (skin == 9) // Black Electron: raised processor die and contact pins
    {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(cx - 8.0f, cy - 7.0f, 16.0f, 16.0f, 2.0f);
        g.setColour(accent.withAlpha(0.92f));
        g.drawRoundedRectangle(cx - 7.0f, cy - 8.0f, 14.0f, 14.0f, 2.0f, 1.3f);
        g.setColour(juce::Colours::white.withAlpha(0.48f));
        g.drawLine(cx - 5.0f, cy - 5.0f, cx + 4.0f, cy - 5.0f, 0.8f);
        for (int i = -1; i <= 1; ++i)
        {
            const float d = static_cast<float>(i) * 5.0f;
            g.drawLine(cx - 11.0f, cy + d, cx - 7.0f, cy + d, 1.0f);
            g.drawLine(cx + 7.0f, cy + d, cx + 11.0f, cy + d, 1.0f);
            g.drawLine(cx + d, cy - 12.0f, cx + d, cy - 8.0f, 1.0f);
            g.drawLine(cx + d, cy + 6.0f, cx + d, cy + 10.0f, 1.0f);
        }
        g.setColour(accent);
        g.fillEllipse(cx - 2.0f, cy - 2.0f, 4.0f, 4.0f);
    }
    else // Porcelain Studio: layered ceramic medallion
    {
        g.setColour(juce::Colour(0xff59636c).withAlpha(0.70f));
        g.drawEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.78f));
        g.drawEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f, 1.0f);
        g.setColour(accent.withAlpha(0.92f));
        juce::Path crest;
        crest.startNewSubPath(cx, cy - 8.0f);
        crest.lineTo(cx + 6.0f, cy);
        crest.lineTo(cx, cy + 8.0f);
        crest.lineTo(cx - 6.0f, cy);
        crest.closeSubPath();
        g.fillPath(crest);
        g.setColour(juce::Colours::white.withAlpha(0.72f));
        g.drawLine(cx - 3.0f, cy - 1.0f, cx + 2.0f, cy - 6.0f, 0.9f);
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
    const int skin = owner.processorRef.getUiSkinId();
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    const float radius = owner.modularRack ? 5.0f
        : skin == 1 ? 4.0f
        : skin == 2 ? 13.0f
        : skin == 3 ? 18.0f
        : skin == 4 ? 3.0f
        : skin == 5 ? 7.0f
        : skin == 6 ? 1.0f
        : skin == 7 ? 16.0f
        : skin == 9 ? 4.0f
        : skin == 10 ? 12.0f : 5.0f;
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

    // Each finish has its own physical surface language, not just a new paint colour.
    {
        juce::Graphics::ScopedSaveState surfaceState(g);
        g.reduceClipRegion(b.toNearestInt());
        if (skin == 1) // machined steel grain
        {
            for (float y = b.getY() + 8.0f; y < b.getBottom(); y += 6.0f)
            {
                g.setColour(juce::Colours::white.withAlpha(0.10f));
                g.drawLine(b.getX() + 8.0f, y, b.getRight() - 8.0f, y, 0.55f);
            }
        }
        else if (skin == 2) // neon edge channels
        {
            g.setColour(juce::Colour(0xffff554d).withAlpha(0.24f));
            g.drawRoundedRectangle(b.reduced(5.0f), juce::jmax(2.0f, radius - 3.0f), 2.0f);
            g.setColour(juce::Colour(0xffff8a70).withAlpha(0.48f));
            g.drawLine(b.getX() + 12.0f, b.getY() + 5.0f,
                       b.getRight() - 12.0f, b.getY() + 5.0f, 1.0f);
        }
        else if (skin == 3) // layered iridescent glass
        {
            for (int band = 0; band < 5; ++band)
            {
                const float offset = static_cast<float>(band) * 9.0f;
                g.setColour(juce::Colour::fromHSV(0.58f + 0.075f * band, 0.55f, 1.0f, 0.12f));
                g.drawLine(b.getX() + 8.0f + offset, b.getBottom() - 5.0f,
                           b.getX() + 42.0f + offset, b.getY() + 5.0f, 1.2f);
            }
            g.setColour(juce::Colours::white.withAlpha(0.18f));
            g.drawRoundedRectangle(b.reduced(2.0f), juce::jmax(3.0f, radius - 2.0f), 1.0f);
        }
        else if (skin == 4) // circuit-board traces and contact pads
        {
            juce::Path trace;
            trace.startNewSubPath(b.getX() + 8.0f, b.getBottom() - 12.0f);
            trace.lineTo(b.getX() + 30.0f, b.getBottom() - 12.0f);
            trace.lineTo(b.getX() + 40.0f, b.getBottom() - 22.0f);
            trace.lineTo(b.getRight() - 10.0f, b.getBottom() - 22.0f);
            g.setColour(juce::Colour(0xff70e5ac).withAlpha(0.40f));
            g.strokePath(trace, juce::PathStrokeType(1.0f));
            g.fillEllipse(b.getX() + 5.0f, b.getBottom() - 15.0f, 5.0f, 5.0f);
            g.fillEllipse(b.getRight() - 13.0f, b.getBottom() - 25.0f, 5.0f, 5.0f);
        }
        else if (skin == 5) // gothic metalwork
        {
            juce::Path crest;
            crest.startNewSubPath(b.getCentreX(), b.getY() + 5.0f);
            crest.lineTo(b.getCentreX() + 9.0f, b.getY() + 16.0f);
            crest.lineTo(b.getCentreX(), b.getY() + 27.0f);
            crest.lineTo(b.getCentreX() - 9.0f, b.getY() + 16.0f);
            crest.closeSubPath();
            g.setColour(juce::Colour(0xffff3658).withAlpha(0.30f));
            g.strokePath(crest, juce::PathStrokeType(1.2f));
            g.drawLine(b.getX() + 7.0f, b.getY() + 5.0f,
                       b.getX() + 7.0f, b.getBottom() - 5.0f, 0.8f);
            g.drawLine(b.getRight() - 7.0f, b.getY() + 5.0f,
                       b.getRight() - 7.0f, b.getBottom() - 5.0f, 0.8f);
        }
        else if (skin == 6) // punk warning tape
        {
            for (float x = b.getX() - 28.0f; x < b.getRight(); x += 22.0f)
            {
                juce::Path stripe;
                stripe.startNewSubPath(x, b.getBottom() - 5.0f);
                stripe.lineTo(x + 13.0f, b.getBottom() - 5.0f);
                stripe.lineTo(x + 22.0f, b.getBottom() - 17.0f);
                stripe.lineTo(x + 9.0f, b.getBottom() - 17.0f);
                stripe.closeSubPath();
                g.setColour(juce::Colour(0xffffd34e).withAlpha(0.42f));
                g.fillPath(stripe);
            }
        }
        else if (skin == 7) // skateboard grip perforations
        {
            for (float y = b.getY() + 8.0f; y < b.getBottom() - 5.0f; y += 9.0f)
                for (float x = b.getX() + 8.0f; x < b.getRight() - 5.0f; x += 10.0f)
                {
                    g.setColour(juce::Colours::black.withAlpha(0.28f));
                    g.fillEllipse(x, y, 1.8f, 1.8f);
                }
        }
        else if (skin == 8) // Doom Ritual: engraved bronze corner medallions
        {
            for (const auto centre : { b.getTopLeft().translated(16.0f, 16.0f),
                                       b.getTopRight().translated(-16.0f, 16.0f) })
            {
                g.setColour(juce::Colour(0xffd6a56c).withAlpha(0.30f));
                g.drawEllipse(centre.x - 6.0f, centre.y - 6.0f, 12.0f, 12.0f, 0.8f);
                g.drawEllipse(centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f, 0.8f);
            }
        }
        else if (skin == 9) // Black Electron: carbon weave and glowing bus traces
        {
            for (float y = b.getY() + 8.0f; y < b.getBottom(); y += 12.0f)
                for (float x = b.getX() + 7.0f; x < b.getRight(); x += 16.0f)
                {
                    g.setColour(juce::Colours::white.withAlpha(0.035f));
                    g.drawLine(x, y, x + 7.0f, y + 4.0f, 0.7f);
                    g.setColour(juce::Colours::black.withAlpha(0.22f));
                    g.drawLine(x, y + 1.0f, x + 7.0f, y + 5.0f, 0.7f);
                }
            juce::Path bus;
            bus.startNewSubPath(b.getX() + 10.0f, b.getBottom() - 13.0f);
            bus.lineTo(b.getX() + 34.0f, b.getBottom() - 13.0f);
            bus.lineTo(b.getX() + 44.0f, b.getBottom() - 23.0f);
            bus.lineTo(b.getRight() - 12.0f, b.getBottom() - 23.0f);
            g.setColour(juce::Colour(0xff9b35ff).withAlpha(0.20f));
            g.strokePath(bus, juce::PathStrokeType(4.0f));
            g.setColour(juce::Colour(0xff36f5e8).withAlpha(0.94f));
            g.strokePath(bus, juce::PathStrokeType(1.0f));
            g.fillEllipse(b.getRight() - 15.0f, b.getBottom() - 26.0f, 5.0f, 5.0f);
        }
        else // Porcelain Studio: satin ceramic grain and champagne inlays
        {
            for (float y = b.getY() + 7.0f; y < b.getBottom(); y += 7.0f)
            {
                g.setColour(juce::Colours::white.withAlpha(0.46f));
                g.drawLine(b.getX() + 8.0f, y, b.getRight() - 8.0f, y, 0.6f);
                g.setColour(juce::Colour(0xff56616a).withAlpha(0.10f));
                g.drawLine(b.getX() + 8.0f, y + 1.1f, b.getRight() - 8.0f, y + 1.1f, 0.6f);
            }
            g.setColour(juce::Colour(0xffa66a32).withAlpha(0.42f));
            g.drawRoundedRectangle(b.reduced(5.0f), juce::jmax(3.0f, radius - 2.0f), 1.2f);
        }
        // Raised clearcoat, double bevel and lower contact shadow.
        g.setColour(juce::Colours::white.withAlpha(skin == 10 ? 0.46f : 0.18f));
        g.drawRoundedRectangle(b.reduced(1.0f), radius, 1.2f);
        g.setColour(juce::Colours::black.withAlpha(0.24f));
        g.drawRoundedRectangle(b.reduced(3.0f), juce::jmax(2.0f, radius - 2.0f), 0.8f);
    }

    drawSkinGlyph(g, b, skin, colour);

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
    if (index < 0 || index >= static_cast<int>(tiles.size()))
        return false;

    // Accept only drags initiated by one of our actual, active pedal tiles.
    return d.sourceComponent == tiles[static_cast<std::size_t>(index)].get()
        && processorRef.isEffectInChain(index);
}

void GBDVPedalboardComponent::itemDropped(const SourceDetails& d)
{
    const int sourceIndex = d.description.toString().getIntValue();
    if (sourceIndex < 0 || sourceIndex >= static_cast<int>(tiles.size())
        || d.sourceComponent != tiles[static_cast<std::size_t>(sourceIndex)].get()
        || !processorRef.isEffectInChain(sourceIndex))
        return;

    // localPosition is relative to this DragAndDropTarget. Tile bounds are
    // also in this component's coordinate space. Expand hit areas slightly
    // so a drop in the narrow gap between adjacent tiles still has a target.
    int targetIndex = -1;
    float nearestDistance = std::numeric_limits<float>::max();
    for (int effect = 0; effect < static_cast<int>(tiles.size()); ++effect)
    {
        if (!processorRef.isEffectInChain(effect))
            continue;

        const auto& tile = tiles[static_cast<std::size_t>(effect)];
        if (tile == nullptr || !tile->isVisible())
            continue;

        const auto bounds = tile->getBounds();
        if (bounds.isEmpty() || !bounds.expanded(10, 8).contains(d.localPosition))
            continue;

        const auto distance = static_cast<float>(
            bounds.getCentre().getDistanceFrom(d.localPosition));
        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            targetIndex = effect;
        }
    }

    if (targetIndex < 0)
        return;

    auto order = processorRef.getEffectOrder();
    if (ufx::moveEffectInOrder(order, sourceIndex, targetIndex))
    {
        processorRef.setEffectOrder(order);
        refreshTiles();
    }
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
        : skin == 9 ? juce::Colour(0xff090514)
        : skin == 10 ? juce::Colour(0xff303941)
        : skin == 3 ? juce::Colour(0xff241333)
        : skin == 5 ? juce::Colour(0xff28101a)
        : skin == 6 ? juce::Colour(0xff302020)
        : skin == 7 ? juce::Colour(0xff10252d)
        : skin == 8 ? juce::Colour(0xff282117)
        : juce::Colour(0xff171b22);
    const auto bottom = modularRack ? juce::Colour(0xff0d1019)
        : skin == 9 ? juce::Colour(0xff010207)
        : skin == 10 ? juce::Colour(0xff0a0f14)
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
