#include "PedalboardComponent.h"
#include "FX/EffectRegistry.h"
#include "SkinImageSafety.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>

namespace
{
juce::Image getEmbeddedDrivePedalArtwork()
{
    // Match the Fuzz skin-loading path: prefer the artwork embedded in the
    // plug-in, validate it, then use the installed AppData skin as fallback.
    static const juce::Image image = []
    {
        for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
        {
            const auto* original = BinaryData::originalFilenames[resource];
            if (original != nullptr
                && juce::File(original).getFileName().equalsIgnoreCase("Drive.png"))
            {
                int imageSize = 0;
                const auto* imageData = BinaryData::getNamedResource(
                    BinaryData::namedResourceList[resource], imageSize);
                if (imageData != nullptr && imageSize > 0)
                {
                    auto embedded = SkinImageSafety::loadFromData(
                        imageData, static_cast<std::size_t>(imageSize));
                    if (embedded.isValid())
                        return embedded;
                }
            }
        }

        const auto appData = juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory);
        const auto artwork = appData.getChildFile("Hunterice Audio")
            .getChildFile("PedalsSkins").getChildFile("Drive").getChildFile("Drive.png");
        return SkinImageSafety::loadFromFile(artwork);
    }();
    return image;
}
juce::Image getEmbeddedFuzzPedalArtwork()
{
    // Prefer the artwork embedded in the VST3. This keeps the pedal face
    // available on clean installs and on every supported DAW/platform.
    // The external AppData copy remains a compatibility fallback for users
    // who have installed a custom replacement skin.
    static const juce::Image image = []
    {
        for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
        {
            const auto* original = BinaryData::originalFilenames[resource];
            if (original != nullptr
                && juce::File(original).getFileName().equalsIgnoreCase("Fuzz.png"))
            {
                int imageSize = 0;
                const auto* imageData = BinaryData::getNamedResource(
                    BinaryData::namedResourceList[resource], imageSize);
                if (imageData != nullptr && imageSize > 0)
                {
                    auto embedded = SkinImageSafety::loadFromData(
                        imageData, static_cast<std::size_t>(imageSize));
                    if (embedded.isValid())
                        return embedded;
                }
            }
        }

        const auto appData = juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory);
        const auto artwork = appData.getChildFile("Hunterice Audio")
            .getChildFile("PedalsSkins").getChildFile("Fuzz").getChildFile("Fuzz.png");
        return SkinImageSafety::loadFromFile(artwork);
    }();
    return image;
}
juce::String effectName(int index)
{
    static const juce::StringArray names {
        "OVERDRIVE", "FUZZ", "AT-03 MODULATION", "HARD CLIP", "PHASER",
        "RING MOD", "FLANGER", "TREM (LEGACY)", "VIBRATO", "DELAY", "AMP / CAB", "PARAMETRIC EQ", "COMPRESSOR"
    };
    return names[juce::jlimit(0, names.size() - 1, index)];
}
juce::StringArray parameterIds(int index)
{
    static const juce::StringArray modPrefixes {
        "phaser", "ring", "flanger", "tremolo", "vibrato", "delay"
    };
    if (index == 0) return { "drive", "driveMix", "level", "driveBass", "driveMid", "driveTreble", "driveBoost", "driveMidFrequency", "driveGate" };
    if (index == 1) return { "fuzzDrive", "fuzzLevel", "fuzzTransistor" };
    if (index == 2) return { "chorusRate", "chorusDepth", "chorusTone", "chorusWidth", "chorusMix", "chorusFeedback" };
    if (index == 3) return { "clipInputGain", "clipThreshold", "clipLevel" };
    if (index == 10) return { "cabDrive", "cabLowCut", "cabHighCut", "cabPresence",
        "cabMicBlend", "cabMicPosition", "cabLevel",
        "cabMicAGain", "cabMicBGain", "cabMicAPosition", "cabMicBPosition",
        "cabMicAEnabled", "cabMicBEnabled" };
    if (index == 11) return { "eqLow", "eqMidGain", "eqMidFrequency", "eqMidQ",
                              "eqHigh", "eqOutput" };
    if (index == 12) return { "compThreshold", "compRatio", "compAttack", "compRelease",
                              "compKnee", "compMakeup" };
    if (index >= 4 && index <= 9)
    {
        const auto prefix = modPrefixes[index - 4];
        return { prefix + "Rate", prefix + "Depth", prefix + "Feedback",
                 prefix + "Tone", prefix + "Width" };
    }
    return {};
}
juce::StringArray parameterNames(int index)
{
    if (index == 0) return { "GAIN", "MIX", "OUTPUT", "BASS", "MIDRANGE", "TREBLE", "BOOST", "MID FREQ", "GATE", "TONE", "BODY", "PRESENCE" };
    if (index == 1) return { "FUZZ", "VOLUME", "TRANSISTOR" };
    if (index == 2) return { "SPEED", "DEPTH", "CTRL", "WIDTH", "MIX", "FEEDBACK" };
    if (index == 3) return { "INPUT", "THRESH", "LEVEL" };
    if (index == 10) return { "DRIVE", "LOW CUT", "HIGH CUT", "PRESENCE",
        "MIC BLEND", "MIC POSITION", "LEVEL",
        "MIC A LVL", "MIC B LVL", "MIC A PAN", "MIC B PAN",
        "MIC A ON", "MIC B ON" };
    if (index == 11) return { "LOW", "MID", "FREQ", "Q", "HIGH", "OUTPUT" };
    if (index == 12) return { "THRESH", "RATIO", "ATTACK", "RELEASE", "KNEE", "MAKEUP" };
    if (index == 5) return { "CARRIER", "DEPTH", "FEEDBACK", "TONE", "WIDTH" };
    if (index == 9) return { "TIME", "DEPTH", "FEEDBACK", "TONE", "WIDTH" };
    return { "RATE", "DEPTH", "FEEDBACK", "TONE", "WIDTH" };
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
    else if (skin >= 11)
    {
        // Artist-specific raised badges: butterfly, gothic crest, waveform,
        // skull, star and geometric marks, all rendered as compact hardware.
        if (skin == 11 || skin == 16 || skin == 26)
        {
            g.fillEllipse(cx - 8.0f, cy - 7.0f, 7.0f, 13.0f);
            g.fillEllipse(cx + 1.0f, cy - 7.0f, 7.0f, 13.0f);
            g.drawLine(cx, cy - 8.0f, cx, cy + 9.0f, 1.4f);
        }
        else if (skin == 12 || skin == 13 || skin == 19)
        {
            juce::Path bat;
            bat.startNewSubPath(cx, cy - 9.0f);
            bat.lineTo(cx - 5.0f, cy - 2.0f);
            bat.lineTo(cx - 10.0f, cy - 7.0f);
            bat.lineTo(cx - 8.0f, cy + 7.0f);
            bat.lineTo(cx, cy + 3.0f);
            bat.lineTo(cx + 8.0f, cy + 7.0f);
            bat.lineTo(cx + 10.0f, cy - 7.0f);
            bat.lineTo(cx + 5.0f, cy - 2.0f);
            bat.closeSubPath();
            g.fillPath(bat);
        }
        else if (skin == 17 || skin == 22 || skin == 28)
        {
            for (int i = 0; i < 5; ++i)
            {
                const float x = cx - 8.0f + static_cast<float>(i) * 4.0f;
                const float hh = 3.0f + static_cast<float>((i * 3) % 5) * 1.6f;
                g.drawLine(x, cy - hh, x, cy + hh, 1.8f);
            }
        }
        else if (skin == 20 || skin == 23 || skin == 24)
        {
            g.drawEllipse(cx - 7.0f, cy - 8.0f, 14.0f, 16.0f, 1.5f);
            g.fillEllipse(cx - 4.0f, cy - 2.0f, 2.2f, 2.2f);
            g.fillEllipse(cx + 2.0f, cy - 2.0f, 2.2f, 2.2f);
            g.drawLine(cx - 4.0f, cy + 5.0f, cx + 4.0f, cy + 5.0f, 1.0f);
        }
        else
        {
            juce::Path star;
            for (int i = 0; i < 10; ++i)
            {
                const float a = -juce::MathConstants<float>::halfPi
                    + juce::MathConstants<float>::pi * static_cast<float>(i) / 5.0f;
                const float rr = (i % 2 == 0 ? 9.0f : 4.0f);
                const juce::Point<float> pt(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
                if (i == 0) star.startNewSubPath(pt); else star.lineTo(pt);
            }
            star.closeSubPath();
            g.fillPath(star);
        }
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
    if (effectIndex == 0 || effectIndex == 1)
        startTimerHz(30);
}

void GBDVPedalboardComponent::PedalTile::timerCallback()
{
    if (!isVisible())
        return;

    const auto order = owner.processorRef.getEffectOrder();
    const auto it = std::find(order.begin(), order.end(), effectIndex);
    const int slot = static_cast<int>(it - order.begin());
    const auto* enabled = owner.processorRef.getParameterState()
        .getRawParameterValue(effectIndex == 0 ? "enabled" : "fuzzEnabled");
    const bool targetOn = owner.processorRef.isEffectInChain(effectIndex)
        && enabled != nullptr
        && enabled->load(std::memory_order_relaxed) >= 0.5f
        && slot >= 0 && slot < static_cast<int>(order.size())
        && owner.processorRef.isSlotEnabled(slot);
    const float target = targetOn ? 1.0f : 0.0f;
    const float previous = ledGlow;
    ledGlow += (target - ledGlow) * (targetOn ? 0.24f : 0.18f);
    if (std::abs(ledGlow - previous) > 0.001f)
        repaint();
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
    const bool inserted = owner.processorRef.isEffectInChain(effectIndex);
    const bool selected = owner.selectedEffect == effectIndex;
    const auto order = owner.processorRef.getEffectOrder();
    const auto slotIt = std::find(order.begin(), order.end(), effectIndex);
    const int slotIndex = static_cast<int>(slotIt - order.begin());
    const int position = slotIndex + 1;
    const bool active = inserted && slotIndex >= 0
        && slotIndex < static_cast<int>(order.size())
        && owner.processorRef.isSlotEnabled(slotIndex);
    const auto colour = pedalColour(owner.processorRef.getPedalColorId(effectIndex));
    const int skin = owner.processorRef.getUiSkinId();
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    if (effectIndex == 0 && !owner.modularRack)
    {
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        const auto artwork = getEmbeddedDrivePedalArtwork();
        if (artwork.isValid())
        {
            const float artHeight = juce::jmin(bounds.getHeight() * 0.98f,
                bounds.getWidth() * (659.0f / 339.0f) * 0.98f);
            const float artWidth = artHeight * (339.0f / 659.0f);
            const auto artBounds = juce::Rectangle<float>(artWidth, artHeight).withCentre(bounds.getCentre());
            // Opaque dark backing prevents transparent pixels in the supplied
            // PNG from washing out against the chassis. Draw the original skin
            // at full opacity, just as the Fuzz pedal artwork is composited.
            g.setColour(juce::Colour(0xff08090c));
            g.fillRoundedRectangle(artBounds.expanded(1.5f).translated(0.0f, 2.0f), 5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.70f));
            g.fillRoundedRectangle(artBounds.expanded(1.0f), 5.0f);
            g.drawImage(artwork, artBounds);
            g.setColour(juce::Colour(0xff9a9da4).withAlpha(0.62f));
            g.drawRoundedRectangle(artBounds, 4.0f, 0.9f);
            for (int i = 0; i < 9; ++i)
            {
                auto* parameter = getDriveParameter(i);
                const float value = parameter != nullptr ? juce::jlimit(0.0f, 1.0f, parameter->getValue()) : 0.5f;
                const auto knob = getDriveKnobBounds(i);
                const float d = knob.getWidth();
                // Only the nine controls printed on the original Drive artwork are interactive.
                const float angle = -2.35f + value * 4.70f;
                const auto centre = knob.getCentre();
                const juce::Point<float> end(centre.x + std::sin(angle) * d * 0.30f,
                    centre.y - std::cos(angle) * d * 0.30f);
                g.setColour(juce::Colours::black.withAlpha(0.82f));
                g.drawLine(centre.x + 0.65f, centre.y + 0.8f,
                    end.x + 0.65f, end.y + 0.8f, juce::jmax(1.4f, d * 0.055f));
                g.setColour(juce::Colour(0xfffff8e9).withAlpha(0.92f));
                g.drawLine(centre.x, centre.y, end.x, end.y,
                    juce::jmax(0.9f, d * 0.032f));
            }
            const auto boost = owner.processorRef.getParameterState().getRawParameterValue("driveBoostEnabled");
            const bool boostOn = boost != nullptr && boost->load(std::memory_order_relaxed) >= 0.5f;
            const float led = artWidth * 0.055f;
            const juce::Point<float> ledCentre(artBounds.getX() + artWidth * 0.82f,
                artBounds.getY() + artHeight * 0.815f);
            g.setColour(juce::Colour(0xffff3c32).withAlpha(0.14f + 0.30f * ledGlow));
            g.fillEllipse(ledCentre.x - led * 1.5f, ledCentre.y - led * 1.5f, led * 3.0f, led * 3.0f);
            g.setColour(active ? juce::Colour(0xff65ffad) : juce::Colour(0xff692929));
            g.fillEllipse(ledCentre.x - led * 0.5f, ledCentre.y - led * 0.5f, led, led);
            if (boostOn)
            {
                g.setColour(juce::Colour(0xffffb14a).withAlpha(0.7f));
                g.drawEllipse(artBounds.getX() + artWidth * 0.17f - led * 0.6f,
                    artBounds.getY() + artHeight * 0.815f - led * 0.6f, led * 1.2f, led * 1.2f, 1.0f);
            }
            if (selected)
            {
                g.setColour(juce::Colour(0xffffd6a0).withAlpha(0.9f));
                g.drawRoundedRectangle(artBounds.expanded(1.0f), 4.0f, 1.3f);
            }
            return;
        }
    }
    if (effectIndex == 1 && !owner.modularRack)
    {
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        const float d = juce::jmin(bounds.getHeight() * 0.98f, bounds.getWidth() * 0.98f);
        const auto face = juce::Rectangle<float>(d, d).withCentre(bounds.getCentre());
        const auto artworkBounds = juce::Rectangle<float>(d * (525.0f / 563.0f), d)
            .withCentre(face.getCentre());
        const auto artwork = getEmbeddedFuzzPedalArtwork();
        const auto teal = juce::Colour(0xff3aa8a6);
        if (selected)
        {
            g.setColour(teal.withAlpha(0.20f));
            g.fillEllipse(face.expanded(5.0f));
        }

        if (artwork.isValid())
        {
            // Treat the supplied photo as a pedal-face skin only. Clip it to
            // the pedal artwork rectangle so it can never cover the tile,
            // neighbouring pedals, or the independent interactive controls.
            g.saveState();
            g.reduceClipRegion(artworkBounds.toNearestInt());
            g.drawImage(artwork, artworkBounds);
            g.restoreState();
        }
        else
        {
            // Procedural Fuzz Face artwork: the original photograph is used
            // when an optional user skin is installed, otherwise the pedal is
            // reconstructed from lightweight vector geometry (no raster asset
            // is embedded in the VST3).
            g.setColour(juce::Colours::black.withAlpha(0.68f));
            g.fillEllipse(face.translated(0.0f, d * 0.012f));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xffa8e8dc),
                face.getTopLeft(), juce::Colour(0xff287f80), face.getBottomRight(), false));
            g.fillEllipse(face);
            g.setColour(juce::Colour(0xffd5fff3).withAlpha(0.55f));
            g.drawEllipse(face.reduced(d * 0.012f), d * 0.009f);

            // Fine stipple suggests the hammered turquoise enamel of the
            // reference enclosure without storing a bitmap texture.
            for (int row = 0; row < 17; ++row)
            {
                const float y = face.getY() + d * (0.075f + 0.018f * row);
                for (int col = 0; col < 19; ++col)
                {
                    const float x = face.getX() + d * (0.075f + 0.047f * col)
                                  + ((row & 1) != 0 ? d * 0.012f : 0.0f);
                    if (face.contains(x, y) && y < face.getY() + d * 0.72f)
                    {
                        const float dot = d * ((row + col) % 3 == 0 ? 0.006f : 0.0035f);
                        g.setColour(((row + col) % 4 == 0
                            ? juce::Colour(0xffeaffea) : juce::Colour(0xff155c60))
                            .withAlpha((row + col) % 4 == 0 ? 0.22f : 0.13f));
                        g.fillEllipse(x, y, dot, dot);
                    }
                }
            }

            // The characteristic black ribbed lower panel.
            juce::Path lowerPanel;
            lowerPanel.startNewSubPath(face.getCentreX(), face.getY() + d * 0.455f);
            lowerPanel.lineTo(face.getX() + d * 0.225f, face.getBottom() - d * 0.025f);
            lowerPanel.lineTo(face.getRight() - d * 0.225f, face.getBottom() - d * 0.025f);
            lowerPanel.closeSubPath();
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff292d30),
                face.getCentreX(), face.getY() + d * 0.48f,
                juce::Colour(0xff050607), face.getCentreX(), face.getBottom(), false));
            g.fillPath(lowerPanel);
            g.saveState();
            g.reduceClipRegion(face.toNearestInt());
            for (int rib = -12; rib <= 12; ++rib)
            {
                const float x = face.getCentreX() + static_cast<float>(rib) * d * 0.018f;
                g.setColour(juce::Colours::white.withAlpha(0.12f));
                g.drawLine(x, face.getY() + d * 0.54f, x, face.getBottom() - d * 0.025f,
                           d * 0.004f);
                g.setColour(juce::Colours::black.withAlpha(0.65f));
                g.drawLine(x + d * 0.004f, face.getY() + d * 0.54f,
                           x + d * 0.004f, face.getBottom() - d * 0.025f, d * 0.003f);
            }
            g.restoreState();

            g.setColour(juce::Colour(0xff153e3d).withAlpha(0.95f));
            g.setFont(juce::Font(juce::FontOptions(juce::jmax(8.0f, d * 0.105f)).withStyle("Bold")));
            g.drawFittedText("FUZZFACE",
                juce::Rectangle<int>(static_cast<int>(face.getX()), static_cast<int>(face.getY()) + static_cast<int>(d * 0.16f),
                    static_cast<int>(face.getWidth()), static_cast<int>(d * 0.16f)),
                juce::Justification::centred, 1);
            g.setFont(juce::Font(juce::FontOptions(juce::jmax(5.5f, d * 0.035f)).withStyle("Bold")));
            g.drawFittedText("OUT", juce::Rectangle<int>(static_cast<int>(face.getX()) + static_cast<int>(d * 0.15f),
                static_cast<int>(face.getY()) + static_cast<int>(d * 0.055f), static_cast<int>(d * 0.18f),
                static_cast<int>(d * 0.07f)), juce::Justification::centred, 1);
            g.drawFittedText("IN", juce::Rectangle<int>(static_cast<int>(face.getX()) + static_cast<int>(d * 0.67f),
                static_cast<int>(face.getY()) + static_cast<int>(d * 0.055f), static_cast<int>(d * 0.18f),
                static_cast<int>(d * 0.07f)), juce::Justification::centred, 1);
            g.drawFittedText("VOLUME", juce::Rectangle<int>(static_cast<int>(face.getX()) + static_cast<int>(d * 0.035f),
                static_cast<int>(face.getY()) + static_cast<int>(d * 0.48f), static_cast<int>(d * 0.20f),
                static_cast<int>(d * 0.07f)), juce::Justification::centred, 1);
            g.drawFittedText("FUZZ", juce::Rectangle<int>(static_cast<int>(face.getX()) + static_cast<int>(d * 0.765f),
                static_cast<int>(face.getY()) + static_cast<int>(d * 0.48f), static_cast<int>(d * 0.19f),
                static_cast<int>(d * 0.07f)), juce::Justification::centred, 1);

            // Small centre jewel and the real metal footswitch are drawn
            // independently so their state can animate and remain clickable.
            const float jewel = d * 0.036f;
            const auto jewelBounds = juce::Rectangle<float>(jewel, jewel).withCentre(
                { face.getCentreX(), face.getY() + d * 0.377f });
            g.setColour(juce::Colour(0xffd5e0d4));
            g.fillEllipse(jewelBounds.expanded(d * 0.008f));
            g.setColour(juce::Colour(0xff53615b));
            g.fillEllipse(jewelBounds.reduced(d * 0.006f));
            const auto foot = getFuzzFootswitchBounds().reduced(d * 0.012f);
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.fillEllipse(foot.expanded(d * 0.025f).translated(0.0f, d * 0.012f));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff0f1eb),
                foot.getTopLeft(), juce::Colour(0xff737a7b), foot.getBottomRight(), false));
            g.fillEllipse(foot);
            g.setColour(juce::Colour(0xff303638));
            g.drawEllipse(foot.reduced(d * 0.018f), d * 0.009f);
            g.setColour(juce::Colours::white.withAlpha(0.52f));
            juce::Path footHighlight;
            footHighlight.addArc(foot.getX() + d * 0.025f, foot.getY() + d * 0.025f,
                foot.getWidth() - d * 0.05f, foot.getHeight() - d * 0.05f,
                -2.7f, -0.5f, true);
            g.strokePath(footHighlight, juce::PathStrokeType(d * 0.012f));
        }

        // Replace the printed knobs with live controls reading the same APVTS
        // values as the hardware encoders. Both views therefore stay in sync.
        const auto drawLiveKnob = [&g, &artworkBounds, d, this](float xRatio,
                                                       const juce::String& parameterId)
        {
            const auto* parameter = owner.processorRef.getParameterState()
                .getParameter(parameterId);
            const float value = parameter != nullptr
                ? juce::jlimit(0.0f, 1.0f, parameter->getValue()) : 0.5f;

            // Layered, all-vector black skirted Fuzz Face control. The lower
            // skirt, machined grip, bevel and inset cap create real depth;
            // the pointer groove and specular sweep rotate with the value.
            const float diameter = d * 0.275f;
            const juce::Point<float> centre(
                artworkBounds.getX() + artworkBounds.getWidth() * xRatio,
                artworkBounds.getY() + artworkBounds.getHeight() * 0.377f);
            const auto knob = juce::Rectangle<float>(diameter, diameter).withCentre(centre);
            const auto skirt = knob.translated(0.0f, d * 0.024f);
            const auto bevel = knob.expanded(d * 0.012f);

            g.setColour(juce::Colours::black.withAlpha(0.78f));
            g.fillEllipse(skirt.expanded(d * 0.012f));
            g.setGradientFill(juce::ColourGradient(
                juce::Colour(0xff50565a), skirt.getTopLeft(),
                juce::Colour(0xff080a0b), skirt.getBottomRight(), false));
            g.fillEllipse(skirt);

            // Fine circumferential grip cuts are part of the knob body,
            // not decorative marks floating around the control.
            for (int tooth = 0; tooth < 40; ++tooth)
            {
                const float a = juce::MathConstants<float>::twoPi
                    * static_cast<float>(tooth) / 40.0f;
                const float outer = diameter * 0.493f;
                const float inner = diameter * 0.445f;
                const float x1 = centre.x + std::cos(a) * outer;
                const float y1 = centre.y + d * 0.024f + std::sin(a) * outer;
                const float x2 = centre.x + std::cos(a) * inner;
                const float y2 = centre.y + d * 0.024f + std::sin(a) * inner;
                g.setColour((tooth % 2 == 0 ? juce::Colours::white : juce::Colours::black)
                            .withAlpha(tooth % 2 == 0 ? 0.22f : 0.62f));
                g.drawLine(x1, y1, x2, y2, juce::jmax(0.65f, d * 0.0045f));
            }

            g.setColour(juce::Colour(0xff050607));
            g.fillEllipse(bevel);
            g.setGradientFill(juce::ColourGradient(
                juce::Colour(0xff34393d), knob.getTopLeft(),
                juce::Colour(0xff030405), knob.getBottomRight(), false));
            g.fillEllipse(knob);
            g.setColour(juce::Colour(0xff9ca2a4).withAlpha(0.72f));
            g.drawEllipse(knob.reduced(d * 0.010f), d * 0.009f);

            const auto face = knob.reduced(d * 0.025f);
            g.setGradientFill(juce::ColourGradient(
                juce::Colour(0xff252a2d), face.getTopLeft(),
                juce::Colour(0xff070809), face.getBottomRight(), false));
            g.fillEllipse(face);
            g.setColour(juce::Colours::white.withAlpha(0.10f));
            g.drawEllipse(face.reduced(d * 0.008f), d * 0.004f);

            // A broad soft reflection gives the black phenolic cap a curved,
            // polished surface without using a texture or bitmap.
            g.setColour(juce::Colours::white.withAlpha(0.13f));
            juce::Path capReflection;
            capReflection.addArc(face.getX() + diameter * 0.15f,
                face.getY() + diameter * 0.11f, diameter * 0.70f,
                diameter * 0.64f, -2.72f, -0.62f, true);
            g.strokePath(capReflection, juce::PathStrokeType(d * 0.018f));

            const float angle = -2.35f + value * 4.70f;
            const float pointerLength = diameter * 0.34f;
            const juce::Point<float> pointerEnd(
                centre.x + std::sin(angle) * pointerLength,
                centre.y - std::cos(angle) * pointerLength);

            // Recessed pointer channel, then its raised ivory insert.
            g.setColour(juce::Colours::black.withAlpha(0.95f));
            g.drawLine(centre.x + d * 0.006f, centre.y + d * 0.006f,
                pointerEnd.x + d * 0.006f, pointerEnd.y + d * 0.006f,
                juce::jmax(2.4f, d * 0.027f));
            g.setColour(juce::Colour(0xfff4f1e8));
            g.drawLine(centre.x, centre.y, pointerEnd.x, pointerEnd.y,
                juce::jmax(1.7f, d * 0.016f));
            g.setColour(juce::Colours::white.withAlpha(0.82f));
            g.fillEllipse(pointerEnd.x - d * 0.009f, pointerEnd.y - d * 0.009f,
                          d * 0.018f, d * 0.018f);

            // The moving highlight follows the cap's rotation, making the
            // entire rotary control read as a turned physical component.
            juce::Path movingHighlight;
            movingHighlight.addArc(face.getX() + diameter * 0.16f,
                face.getY() + diameter * 0.16f, diameter * 0.68f,
                diameter * 0.68f, -0.48f, 0.28f, true);
            movingHighlight.applyTransform(
                juce::AffineTransform::rotation(angle, centre.x, centre.y));
            g.setColour(juce::Colours::white.withAlpha(0.25f));
            g.strokePath(movingHighlight, juce::PathStrokeType(d * 0.012f));
        };
        drawLiveKnob(0.19f, "fuzzDrive");
        drawLiveKnob(0.81f, "fuzzLevel");

        // The archive's Fuzz pedal is a Fuzz Face Mini. Its voice selector
        // switches between the two documented transistor variants only.
        // Big Muff is a separate archive pedal and must not be blended into this model.
        const auto modelSwitch = getFuzzModelSwitchBounds();
        const auto* transistorMode = owner.processorRef.getParameterState()
            .getRawParameterValue("fuzzTransistor");
        const int voiceIndex = transistorMode != nullptr
            && transistorMode->load(std::memory_order_relaxed) >= 0.5f ? 1 : 0;
        const auto track = modelSwitch.reduced(modelSwitch.getWidth() * 0.30f,
                                                modelSwitch.getHeight() * 0.20f);
        g.setColour(juce::Colours::black.withAlpha(0.78f));
        g.fillRoundedRectangle(modelSwitch, modelSwitch.getHeight() * 0.42f);
        g.setColour(juce::Colour(0xffc7d9d4).withAlpha(0.86f));
        g.drawRoundedRectangle(modelSwitch, modelSwitch.getHeight() * 0.42f, 0.8f);
        g.setColour(juce::Colour(0xff28373a));
        g.fillRoundedRectangle(track, track.getHeight() * 0.5f);
        const float toggleSize = track.getHeight() * 0.82f;
        const float toggleX = track.getX()
            + (track.getWidth() - toggleSize) * (static_cast<float>(voiceIndex) * 0.5f);
        const auto toggle = juce::Rectangle<float>(toggleSize, toggleSize)
            .withCentre({ toggleX + toggleSize * 0.5f, track.getCentreY() });
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff0f3ed),
            toggle.getTopLeft(), juce::Colour(0xff657276), toggle.getBottomRight(), false));
        g.fillEllipse(toggle);
        g.setColour(juce::Colour(0xffe8f4ee));
        g.setFont(juce::Font(juce::FontOptions(juce::jmax(5.5f, d * 0.042f)).withStyle("Bold")));
        g.drawFittedText("GE", juce::Rectangle<float>(face.getX() + d * 0.035f,
            modelSwitch.getY(), d * 0.15f, modelSwitch.getHeight()).toNearestInt(),
            juce::Justification::centred, 1);
        g.drawFittedText("SI", juce::Rectangle<float>(face.getRight() - d * 0.185f,
            modelSwitch.getY(), d * 0.15f, modelSwitch.getHeight()).toNearestInt(),
            juce::Justification::centred, 1);

        // Softly animate the jewel already present in the photo.
        const float glow = juce::jlimit(0.0f, 1.0f, ledGlow);
        const juce::Point<float> ledCentre(artworkBounds.getX() + artworkBounds.getWidth() * 0.50f,
                                           artworkBounds.getY() + artworkBounds.getHeight() * 0.38f);
        const float ledDiameter = d * 0.055f;
        if (glow > 0.002f)
        {
            g.setColour(juce::Colour(0xffff3028).withAlpha(0.12f + 0.25f * glow));
            g.fillEllipse(ledCentre.x - ledDiameter * 1.65f,
                          ledCentre.y - ledDiameter * 1.65f,
                          ledDiameter * 3.3f, ledDiameter * 3.3f);
            g.setColour(juce::Colour(0xffff4b40).withAlpha(0.18f + 0.62f * glow));
            g.fillEllipse(ledCentre.x - ledDiameter * 0.62f,
                          ledCentre.y - ledDiameter * 0.62f,
                          ledDiameter * 1.24f, ledDiameter * 1.24f);
        }

        if (!inserted)
        {
            g.setColour(juce::Colours::black.withAlpha(0.14f));
            g.fillEllipse(face);
        }
        g.setColour(selected ? juce::Colour(0xffffe2a2) : juce::Colours::white.withAlpha(0.30f));
        g.drawEllipse(face.reduced(0.5f), selected ? 2.0f : 0.9f);
        return;
    }
    const float radius = owner.modularRack ? 5.0f
        : skin == 1 ? 4.0f
        : skin == 2 ? 13.0f
        : skin == 3 ? 18.0f
        : skin == 4 ? 3.0f
        : skin == 5 ? 7.0f
        : skin == 6 ? 1.0f
        : skin == 7 ? 16.0f
        : skin == 9 ? 4.0f
        : skin == 10 ? 12.0f
        : skin >= 11 ? 2.5f + static_cast<float>((skin - 11) % 6) * 2.0f : 5.0f;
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
        else if (skin >= 11)
        {
            // Small laminated sticker fragments on the pedal tile echo the
            // full-chassis collage without obscuring labels or footswitches.
            const auto paper = skin == 15 || skin == 25 ? juce::Colour(0xfff0d7e4)
                : skin == 26 ? juce::Colour(0xffd9d2ee)
                : skin == 27 ? juce::Colour(0xffd6e8ed)
                : juce::Colour(0xffd5d0ce);
            juce::Path scrap;
            scrap.startNewSubPath(b.getX() + b.getWidth() * 0.58f, b.getY() + 7.0f);
            scrap.lineTo(b.getRight() - 7.0f, b.getY() + 11.0f);
            scrap.lineTo(b.getRight() - 12.0f, b.getY() + 29.0f);
            scrap.lineTo(b.getX() + b.getWidth() * 0.55f, b.getY() + 25.0f);
            scrap.closeSubPath();
            g.setColour(paper.withAlpha(0.30f));
            g.fillPath(scrap);
            g.setColour(juce::Colours::white.withAlpha(0.42f));
            g.drawLine(b.getX() + 9.0f, b.getBottom() - 10.0f,
                       b.getRight() - 12.0f, b.getBottom() - 10.0f, 0.8f);
            g.setColour(colour.withAlpha(0.30f));
            for (int i = 0; i < 4; ++i)
                g.drawLine(b.getX() + 10.0f + i * 5.0f, b.getY() + 37.0f,
                           b.getX() + 14.0f + i * 5.0f, b.getY() + 30.0f, 0.8f);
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
    if (skin >= 11)
    {
        const auto mark = skin == 11 ? "EV" : skin == 12 ? "MM" : skin == 13 ? "SOM"
            : skin == 14 ? "MCR" : skin == 15 ? "AV" : skin == 16 ? "CC"
            : skin == 17 ? "JD" : skin == 18 ? "SALEM" : skin == 19 ? "GHOST"
            : skin == 20 ? "GM" : skin == 21 ? "LB" : skin == 22 ? "LP"
            : skin == 23 ? "KORN" : skin == 24 ? "DT" : skin == 25 ? "PARA"
            : skin == 26 ? "DREAM" : skin == 27 ? "VHS" : "NIN";
        auto sticker = juce::Rectangle<float>(b.getRight() - 39.0f, b.getBottom() - 36.0f, 31.0f, 16.0f);
        g.setColour(juce::Colours::black.withAlpha(0.36f));
        g.fillRoundedRectangle(sticker.translated(1.5f, 2.0f), 2.0f);
        g.setColour(juce::Colour(0xffe6e0d9).withAlpha(0.86f));
        g.fillRoundedRectangle(sticker, 2.0f);
        g.setColour(juce::Colour(0xff17151a));
        g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
        g.drawFittedText(mark, sticker.toNearestInt().reduced(1), juce::Justification::centred, 1);
    }

    // The Pedalboard view uses compact, raised pedal controls; the Rack view
    // uses rack rails and patch sockets in the exact same tile footprint.
    if (!owner.modularRack)
    {
        for (int i = 0; i < 2; ++i)
        {
            const float diameter = 15.5f;
            const float knobX = b.getX() + 13.0f + static_cast<float>(i) * 21.0f;
            const float knobY = b.getY() + 13.0f;
            g.setColour(juce::Colours::black.withAlpha(0.68f));
            g.fillEllipse(knobX - 1.0f, knobY + 2.0f, diameter + 2.0f, diameter + 2.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9a9da7),
                knobX, knobY, juce::Colour(0xff171922), knobX + diameter, knobY + diameter, false));
            g.fillEllipse(knobX, knobY, diameter, diameter);
            g.setColour(juce::Colours::white.withAlpha(0.52f));
            g.drawEllipse(knobX + 0.7f, knobY + 0.7f, diameter - 1.4f, diameter - 1.4f, 0.7f);
            const auto genericIds = parameterIds(effectIndex);
            const auto* genericParameter = i < genericIds.size()
                ? owner.processorRef.getParameterState().getParameter(genericIds[i]) : nullptr;
            const float genericValue = genericParameter != nullptr
                ? juce::jlimit(0.0f, 1.0f, genericParameter->getValue()) : 0.5f;
            const float markAngle = -2.35f + 4.70f * genericValue;
            g.setColour(juce::Colours::black.withAlpha(0.86f));
            g.drawLine(knobX + diameter * 0.5f, knobY + diameter * 0.5f,
                       knobX + diameter * 0.5f + std::sin(markAngle) * 4.2f,
                       knobY + diameter * 0.5f - std::cos(markAngle) * 4.2f, 1.3f);
            g.setColour(juce::Colours::white.withAlpha(0.28f));
            g.fillEllipse(knobX + 2.0f, knobY + 1.6f, 3.2f, 2.0f);
        }
    }
    else
    {
        g.setColour(juce::Colours::black.withAlpha(0.62f));
        g.fillRoundedRectangle(b.reduced(5.0f, 8.0f).withHeight(5.0f), 2.0f);
        g.setColour(colour.brighter(0.32f).withAlpha(0.76f));
        g.drawLine(b.getX() + 8.0f, b.getY() + 17.0f, b.getRight() - 8.0f, b.getY() + 17.0f, 1.2f);
        for (int socket = 0; socket < 3; ++socket)
        {
            const float sx = b.getX() + 13.0f + static_cast<float>(socket) * 19.0f;
            g.setColour(juce::Colours::black.withAlpha(0.88f));
            g.fillEllipse(sx, b.getBottom() - 21.0f, 9.0f, 9.0f);
            g.setColour(colour.withAlpha(0.58f));
            g.drawEllipse(sx + 1.5f, b.getBottom() - 19.5f, 6.0f, 6.0f, 0.9f);
        }
    }

    if (effectIndex == 2 && !owner.modularRack)
    {
        const auto* mode = owner.processorRef.getParameterState()
            .getRawParameterValue("chorusMode");
        static const juce::StringArray modeNames {
            "CHORUS", "TREMOLO", "FLANGER", "PHASER", "VIBRATO",
            "PHASE", "LIQUID", "AUTO-WAH", "SLOW RING", "LO-BIT"
        };
        const int modeIndex = mode != nullptr
            ? juce::jlimit(0, modeNames.size() - 1,
                static_cast<int>(std::lround(mode->load(std::memory_order_relaxed)))) : 0;
        const auto modeBounds = juce::Rectangle<float>(
            b.getRight() - 73.0f, b.getY() + 8.0f, 66.0f, 20.0f);
        const bool digitalMode = modeIndex == 8 || modeIndex == 9;
        g.setColour(juce::Colours::black.withAlpha(0.78f));
        g.fillRoundedRectangle(modeBounds.translated(0.0f, 1.5f), 4.0f);
        g.setGradientFill(juce::ColourGradient(
            digitalMode ? juce::Colour(0xff7c343b) : juce::Colour(0xff286b70),
            modeBounds.getTopLeft(),
            digitalMode ? juce::Colour(0xff35171e) : juce::Colour(0xff102b31),
            modeBounds.getBottomRight(), false));
        g.fillRoundedRectangle(modeBounds, 4.0f);
        g.setColour(juce::Colours::white.withAlpha(0.66f));
        g.drawRoundedRectangle(modeBounds, 4.0f, 0.8f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(9.4f).withStyle("Bold")));
        g.drawFittedText(modeNames[modeIndex],
            modeBounds.toNearestInt().reduced(2, 1), juce::Justification::centred, 1);
    }

    // Compact physical bypass switch for every non-specialized pedal tile.
    if (!owner.modularRack)
    {
        const auto footswitch = getGenericFootswitchBounds();
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillEllipse(footswitch.expanded(2.2f).translated(0.0f, 1.5f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe6e8e8),
            footswitch.getTopLeft(), juce::Colour(0xff555d63),
            footswitch.getBottomRight(), false));
        g.fillEllipse(footswitch);
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.drawEllipse(footswitch.reduced(0.8f), 0.8f);
        g.setColour(active ? juce::Colour(0xff9affc2) : juce::Colour(0xffd77b7b));
        g.fillEllipse(footswitch.getCentreX() - 2.0f, footswitch.getY() + 2.0f, 4.0f, 4.0f);
    }

    const auto neonText = owner.accentOverride.isTransparent()
        ? juce::Colours::white
        : owner.accentOverride.withBrightness(juce::jmax(0.88f, owner.accentOverride.getBrightness()));

    g.setColour(juce::Colours::white.withAlpha(0.25f));
    g.drawLine(b.getX()+radius, b.getY()+1.0f, b.getRight()-radius, b.getY()+1.0f, 1.2f);
    g.setColour(selected ? neonText : juce::Colours::white.withAlpha(0.24f));
    g.drawRoundedRectangle(b.reduced(1), radius, selected ? 2.3f : 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.30f));
    g.drawRoundedRectangle(b.reduced(3), juce::jmax(2.0f, radius-2.0f), 0.8f);
    g.setColour(neonText.withAlpha(active ? 0.99f : 0.66f));
    g.setFont(juce::Font(juce::FontOptions(owner.modularRack ? 12.5f : 14.5f).withStyle("Bold")));
    auto titleBounds = getLocalBounds().reduced(4, 0);
    titleBounds.setY(juce::roundToInt(b.getY() + 34.0f));
    titleBounds.setHeight(24);
    g.drawFittedText(juce::String(position).paddedLeft('0', 2) + "  " + effectName(effectIndex),
                     titleBounds, juce::Justification::centred, 1);
    const auto led = active ? juce::Colour(0xff8dffbd) : juce::Colour(0xffff8c86);
    g.setColour(led.withAlpha(active ? 0.18f : 0.10f));
    g.fillEllipse(b.getRight()-19, b.getY()+5, 14, 14);
    g.setColour(led);
    g.fillEllipse(b.getRight() - 15, b.getY() + 9, 6, 6);
    g.setColour(juce::Colours::white.withAlpha(0.58f));
    g.drawEllipse(b.getRight() - 15, b.getY() + 9, 6, 6, 0.7f);
    g.setColour(neonText.withAlpha(0.88f));
    g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
    const auto stateText = active ? (selected ? "SELECTED  /  ACTIVE" : "IN SIGNAL CHAIN")
        : inserted ? (selected ? "SELECTED  /  BYPASSED" : "BYPASSED")
                   : "AVAILABLE MODULE";
    g.drawText(stateText, getLocalBounds().reduced(5, 2).removeFromBottom(15),
               juce::Justification::centred, false);
}

juce::RangedAudioParameter* GBDVPedalboardComponent::PedalTile::getFuzzParameter(int i) const noexcept{
    if(effectIndex!=1||i<0||i>1)return nullptr;
    return owner.processorRef.getParameterState().getParameter(i==0?"fuzzDrive":"fuzzLevel");
}
juce::RangedAudioParameter* GBDVPedalboardComponent::PedalTile::getDriveParameter(int i) const noexcept
{
    static const char* ids[] { "drive", "driveMix", "level", "driveBass", "driveMid",
        "driveTreble", "driveBoost", "driveMidFrequency", "driveGate" };
    return i >= 0 && i < 9 ? owner.processorRef.getParameterState().getParameter(ids[i]) : nullptr;
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getDriveKnobBounds(int i) const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float h = juce::jmin(b.getHeight() * 0.98f, b.getWidth() * (659.0f / 339.0f) * 0.98f);
    const float w = h * (339.0f / 659.0f);
    const auto art = juce::Rectangle<float>(w, h).withCentre(b.getCentre());
    static constexpr float x[] { 0.18f, 0.50f, 0.815f, 0.18f, 0.50f, 0.815f,
                                  0.18f, 0.50f, 0.815f };
    static constexpr float y[] { 0.155f, 0.155f, 0.155f, 0.327f, 0.327f, 0.327f,
                                  0.452f, 0.452f, 0.452f };
    const float diameter = w * (i >= 6 ? 0.125f : 0.202f);
    return juce::Rectangle<float>(diameter, diameter).withCentre(
        { art.getX() + w * x[i], art.getY() + h * y[i] });
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getDriveFootswitchBounds(int i) const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float h = juce::jmin(b.getHeight() * 0.98f, b.getWidth() * (659.0f / 339.0f) * 0.98f);
    const float w = h * (339.0f / 659.0f);
    const auto art = juce::Rectangle<float>(w, h).withCentre(b.getCentre());
    return juce::Rectangle<float>(w * 0.22f, h * 0.105f).withCentre({
        art.getX() + w * (i == 0 ? 0.17f : 0.82f), art.getY() + h * 0.89f });
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getFuzzKnobBounds(int i) const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float d = juce::jmin(b.getHeight() * 0.98f, b.getWidth() * 0.98f);
    const auto artwork = juce::Rectangle<float>(d * (525.0f / 563.0f), d)
        .withCentre(b.getCentre());
    const float size = d * 0.275f;
    const float x = artwork.getX() + artwork.getWidth() * (i == 0 ? 0.19f : 0.81f);
    const float y = artwork.getY() + artwork.getHeight() * 0.377f;
    return juce::Rectangle<float>(size, size).withCentre({ x, y });
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getFuzzFootswitchBounds() const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const float d = juce::jmin(b.getHeight() * 0.98f, b.getWidth() * 0.98f);
    const auto artwork = juce::Rectangle<float>(d * (525.0f / 563.0f), d)
        .withCentre(b.getCentre());
    const float size = d * 0.20f;
    return juce::Rectangle<float>(size, size).withCentre({
        artwork.getCentreX(), artwork.getY() + artwork.getHeight() * 0.83f });
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getFuzzModelSwitchBounds() const noexcept{
    const auto b=getLocalBounds().toFloat().reduced(2);const float d=juce::jmin(b.getHeight()*.98f,b.getWidth()*.98f);
    const auto face=juce::Rectangle<float>(d,d).withCentre(b.getCentre());
    return juce::Rectangle<float>(d*.58f,d*.085f).withCentre({face.getCentreX(),face.getY()+d*.555f});
}
juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getGenericKnobBounds(int i) const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(3.0f);
    const float diameter = 15.5f;
    const float x = b.getX() + 13.0f + static_cast<float>(i) * 21.0f;
    const float y = b.getY() + 13.0f;
    return juce::Rectangle<float>(diameter, diameter).translated(x, y);
}

juce::Rectangle<float> GBDVPedalboardComponent::PedalTile::getGenericFootswitchBounds() const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(3.0f);
    return juce::Rectangle<float>(14.0f, 14.0f).withCentre(
        { b.getCentreX(), b.getBottom() - 27.0f });
}

void GBDVPedalboardComponent::PedalTile::mouseDown(const juce::MouseEvent& e){
    if(!e.mods.isLeftButtonDown())return;
    if(effectIndex==0&&!owner.modularRack){
        if(getDriveFootswitchBounds(0).expanded(3.0f).contains(e.position)){
            if(auto* p=owner.processorRef.getParameterState().getParameter("driveBoostEnabled")){
                p->beginChangeGesture();p->setValueNotifyingHost(p->getValue()<0.5f?1.0f:0.0f);p->endChangeGesture();}
            repaint();return;}
        if(getDriveFootswitchBounds(1).expanded(3.0f).contains(e.position)){
            const bool wasInserted=owner.processorRef.isEffectInChain(effectIndex);
            if(!wasInserted)owner.processorRef.setEffectInChain(effectIndex,true);
            const auto order=owner.processorRef.getEffectOrder();
            const auto it=std::find(order.begin(),order.end(),effectIndex);
            const int slot=static_cast<int>(it-order.begin());
            if(slot>=0&&slot<10){
                if(auto* p=owner.processorRef.getParameterState().getParameter("enabled")){
                    p->beginChangeGesture();p->setValueNotifyingHost(1.0f);p->endChangeGesture();}
                owner.processorRef.setSlotEnabled(slot,wasInserted?!owner.processorRef.isSlotEnabled(slot):true);}
            owner.refreshTiles();repaint();return;}
        for(int i=0;i<12;++i)if(getDriveKnobBounds(i).expanded(2.0f).contains(e.position)){
            if(auto* p=getDriveParameter(i)){draggedDriveParameter=i;dragStartY=e.position.y;dragStartNormalised=p->getValue();
                p->beginChangeGesture();setMouseCursor(juce::MouseCursor::UpDownResizeCursor);return;}}
    }
    if(effectIndex==1&&!owner.modularRack){
        if(getFuzzModelSwitchBounds().expanded(3).contains(e.position)){
            auto& state = owner.processorRef.getParameterState();
            auto* transistor = state.getParameter("fuzzTransistor");
            if(transistor != nullptr){
                const auto* transistorRaw = state.getRawParameterValue("fuzzTransistor");
                const bool isSilicon = transistorRaw != nullptr
                    && transistorRaw->load(std::memory_order_relaxed) >= 0.5f;
                transistor->beginChangeGesture();
                transistor->setValueNotifyingHost(isSilicon ? 0.0f : 1.0f);
                transistor->endChangeGesture();
            }
            repaint();return;}
        if(getFuzzFootswitchBounds().expanded(3).contains(e.position)){
            // The pedal's own footswitch controls the chain slot bypass. If the
            // pedal has not been inserted yet, the first press inserts and powers it on.
            const bool wasInserted = owner.processorRef.isEffectInChain(effectIndex);
            if (!wasInserted)
                owner.processorRef.setEffectInChain(effectIndex, true);
            const bool insertedNow = owner.processorRef.isEffectInChain(effectIndex);
            if (insertedNow)
            {
                const auto order = owner.processorRef.getEffectOrder();
                const auto it = std::find(order.begin(), order.end(), effectIndex);
                const int slot = static_cast<int>(it - order.begin());
                if (slot >= 0 && slot < 10)
                {
                    if (auto* p = owner.processorRef.getParameterState().getParameter("fuzzEnabled"))
                    {
                        p->beginChangeGesture();
                        p->setValueNotifyingHost(1.0f);
                        p->endChangeGesture();
                    }
                    // First press inserts and enables; later presses toggle bypass.
                    const bool nextState = wasInserted
                        ? !owner.processorRef.isSlotEnabled(slot) : true;
                    owner.processorRef.setSlotEnabled(slot, nextState);
                }
            }
            owner.refreshTiles();
            repaint();return;}
        for(int i=0;i<2;++i)if(getFuzzKnobBounds(i).expanded(3).contains(e.position)){
            if(auto* p=getFuzzParameter(i)){draggedFuzzParameter=i;dragStartY=e.position.y;dragStartNormalised=p->getValue();
                p->beginChangeGesture();setMouseCursor(juce::MouseCursor::UpDownResizeCursor);return;}}
    }
    if (!owner.modularRack)
    {
        if (effectIndex == 2)
        {
            const auto bounds = getLocalBounds().toFloat().reduced(3.0f);
            const auto modeBounds = juce::Rectangle<float>(
                bounds.getRight() - 73.0f, bounds.getY() + 8.0f, 66.0f, 20.0f);
            if (modeBounds.expanded(3.0f).contains(e.position))
            {
                if (auto* mode = owner.processorRef.getParameterState().getParameter("chorusMode"))
                {
                    constexpr int modeCount = 10;
                    const int currentMode = juce::jlimit(0, modeCount - 1,
                        static_cast<int>(std::lround(mode->getValue()
                            * static_cast<float>(modeCount - 1))));
                    const int nextMode = (currentMode + 1) % modeCount;
                    mode->beginChangeGesture();
                    mode->setValueNotifyingHost(static_cast<float>(nextMode)
                        / static_cast<float>(modeCount - 1));
                    mode->endChangeGesture();
                }
                repaint();
                return;
            }
        }

        if (getGenericFootswitchBounds().expanded(4.0f).contains(e.position))
        {
            const bool wasInserted = owner.processorRef.isEffectInChain(effectIndex);
            if (!wasInserted)
                owner.processorRef.setEffectInChain(effectIndex, true);
            const auto order = owner.processorRef.getEffectOrder();
            const auto it = std::find(order.begin(), order.end(), effectIndex);
            const int slot = static_cast<int>(it - order.begin());
            if (slot >= 0 && slot < static_cast<int>(order.size()))
                owner.processorRef.setSlotEnabled(slot,
                    wasInserted ? !owner.processorRef.isSlotEnabled(slot) : true);
            owner.refreshTiles();
            repaint();
            return;
        }

        const auto ids = parameterIds(effectIndex);
        for (int i = 0; i < juce::jmin(2, ids.size()); ++i)
        {
            if (!getGenericKnobBounds(i).expanded(3.0f).contains(e.position))
                continue;
            if (auto* parameter = owner.processorRef.getParameterState().getParameter(ids[i]))
            {
                draggedGenericParameter = i;
                dragStartY = e.position.y;
                dragStartNormalised = parameter->getValue();
                parameter->beginChangeGesture();
                setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
                return;
            }
        }
    }
    owner.selectEffect(effectIndex);
}
void GBDVPedalboardComponent::PedalTile::mouseDrag(const juce::MouseEvent& e){
    if(draggedDriveParameter>=0){if(auto* p=getDriveParameter(draggedDriveParameter))
        p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,dragStartNormalised+(dragStartY-e.position.y)/120.0f));
        repaint();return;}
    if (draggedFuzzParameter >= 0)
    {
        if (auto* p = getFuzzParameter(draggedFuzzParameter))
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f,
                dragStartNormalised + (dragStartY - e.position.y) / 120.0f));
        repaint();
        return;
    }
    if (draggedGenericParameter >= 0)
    {
        const auto ids = parameterIds(effectIndex);
        if (draggedGenericParameter < ids.size())
            if (auto* p = owner.processorRef.getParameterState().getParameter(ids[draggedGenericParameter]))
                p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f,
                    dragStartNormalised + (dragStartY - e.position.y) / 120.0f));
        repaint();
    }
}
void GBDVPedalboardComponent::PedalTile::mouseUp(const juce::MouseEvent&){
    if(draggedDriveParameter>=0)if(auto* p=getDriveParameter(draggedDriveParameter))p->endChangeGesture();
    draggedDriveParameter=-1;
    if(draggedFuzzParameter>=0)if(auto* p=getFuzzParameter(draggedFuzzParameter))p->endChangeGesture();
    if (draggedGenericParameter >= 0)
    {
        const auto ids = parameterIds(effectIndex);
        if (draggedGenericParameter < ids.size())
            if (auto* p = owner.processorRef.getParameterState().getParameter(ids[draggedGenericParameter]))
                p->endChangeGesture();
    }
    draggedFuzzParameter=-1;
    draggedGenericParameter=-1;
    setMouseCursor(juce::MouseCursor::PointingHandCursor);}
void GBDVPedalboardComponent::PedalTile::mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w){
    if(owner.modularRack)return;
    if(effectIndex==0){for(int i=0;i<12;++i)if(getDriveKnobBounds(i).expanded(3).contains(e.position)){
        if(auto* p=getDriveParameter(i)){p->beginChangeGesture();p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,p->getValue()+w.deltaY*0.035f));p->endChangeGesture();repaint();}return;}}
    if(effectIndex==1){for(int i=0;i<2;++i)if(getFuzzKnobBounds(i).expanded(3).contains(e.position)){
        if(auto* p=getFuzzParameter(i)){p->beginChangeGesture();p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,p->getValue()+w.deltaY*.035f));p->endChangeGesture();repaint();}return;}return;}
    const auto ids = parameterIds(effectIndex);
    for (int i = 0; i < juce::jmin(2, ids.size()); ++i)
        if (getGenericKnobBounds(i).expanded(3.0f).contains(e.position))
            if (auto* p = owner.processorRef.getParameterState().getParameter(ids[i]))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue() + w.deltaY * 0.035f));
                p->endChangeGesture();
                repaint();
                return;
            }
}

class GBDVPedalboardComponent::PatchCableOverlay final : public juce::Component
{
public:
    explicit PatchCableOverlay(GBDVPedalboardComponent& ownerIn) : owner(ownerIn)
    {
        // This is a transparent visual layer above the pedal tiles. It must
        // never intercept knob, switch, drag or pedal-selection input.
        setOpaque(false);
        setInterceptsMouseClicks(false, false);
        setAlwaysOnTop(true);
    }

    void paint(juce::Graphics& g) override
    {
        owner.paintPatchCables(g);
    }

private:
    GBDVPedalboardComponent& owner;
};

// Keep unique_ptr destruction in this translation unit, after the overlay type is complete.
GBDVPedalboardComponent::~GBDVPedalboardComponent() = default;

GBDVPedalboardComponent::GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& p)
    : processorRef(p)
{
    sectionTitle.setText("PEDALBOARD", juce::dontSendNotification);
    sectionTitle.setColour(juce::Label::textColourId, juce::Colour(0xfff4e9e9));
    sectionTitle.setFont(juce::Font(juce::FontOptions(16.5f).withStyle("Bold")));
    addAndMakeVisible(sectionTitle);

    displayLabel.setJustificationType(juce::Justification::centred);
    displayLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffbd72));
    displayLabel.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    addAndMakeVisible(displayLabel);

    for (auto* button : { &displayPreviousButton, &displayNextButton })
    {
        button->setClickingTogglesState(false);
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff30242d));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff75404d));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffc0ad));
        button->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        button->setTooltip("Switch OLED display page");
        addAndMakeVisible(*button);
        button->setVisible(false); // Navigation is moved to the hardware control deck.
    }
    displayPreviousButton.setTooltip("Previous OLED page: Library, Chain, Engine, VU Meter or Spectrum");
    displayNextButton.setTooltip("Next OLED page: Library, Chain, Engine, VU Meter or Spectrum");
    displayPreviousButton.onClick = [this] { setDisplayPage(-1); };
    displayNextButton.onClick = [this] { setDisplayPage(1); };

    librarySearch.setTextToShowWhenEmpty("SEARCH EFFECTS  /  e.g. fuzz, delay, space", juce::Colour(0xff8d8798));
    librarySearch.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff11101a));
    librarySearch.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    librarySearch.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff6f4a91));
    librarySearch.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffbd83ff));
    librarySearch.onTextChange = [this] { rebuildLibrary(); };
    addAndMakeVisible(librarySearch);
    librarySearch.setVisible(false); // Search is intentionally replaced by the hardware category selector.

    categorySelector.addItem("ALL ARCHIVE DEVICES", 1);
    categorySelector.addItem("DYNAMICS", 2);
    categorySelector.addItem("AMP / CAB", 3);
    categorySelector.addItem("VOCAL", 4);
    categorySelector.addItem("MODULATION", 5);
    categorySelector.addItem("DRIVE", 6);
    categorySelector.addItem("TONE / MASTERING", 7);
    categorySelector.addItem("TIME / SPACE", 8);
    categorySelector.addItem("FILTER", 9);
    categorySelector.addItem("PITCH", 10);
    categorySelector.addItem("SYNTH", 11);
    categorySelector.setSelectedId(1, juce::dontSendNotification);
    categorySelector.onChange = [this] { rebuildLibrary(); };
    addAndMakeVisible(categorySelector);
    categorySelector.setVisible(false); // controlled by the chassis category encoder

    librarySelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11101a));
    librarySelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    librarySelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff6f4a91));
    librarySelector.onChange = [this] { updateLibraryStatus(); refreshTiles(); };
    addAndMakeVisible(librarySelector);
    librarySelector.setVisible(false); // controlled by the large chassis effect encoder
    libraryStatus.setColour(juce::Label::textColourId, juce::Colour(0xffc6b3db));
    libraryStatus.setFont(juce::Font(juce::FontOptions(13.5f).withStyle("Bold")));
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
    addButton.setVisible(false); // mirrored by the physical chassis key

    removeButton.onClick = [this]
    {
        processorRef.setEffectInChain(selectedEffect, false);
        refreshTiles();
    };
    removeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff343238));
    removeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(removeButton);
    removeButton.setVisible(false);

    moveEarlierButton.setTooltip("Move the selected effect one position earlier in the signal chain");
    moveLaterButton.setTooltip("Move the selected effect one position later in the signal chain");
    for (auto* button : { &moveEarlierButton, &moveLaterButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25202d));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff75445f));
        button->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        addAndMakeVisible(*button);
        button->setVisible(false);
    }
    moveEarlierButton.onClick = [this] { moveSelectedEffect(-1); };
    moveLaterButton.onClick = [this] { moveSelectedEffect(1); };

    colourLabel.setText("MODULE FINISH", juce::dontSendNotification);
    colourLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe6dce0));
    colourLabel.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
    addAndMakeVisible(colourLabel);
    colourLabel.setVisible(false); // legacy per-pedal colour picker is intentionally hidden
    const juce::StringArray names { "Crimson", "Amber", "Ocean", "Emerald", "Violet", "Sand", "Graphite", "Pearl" };
    for (int i = 0; i < names.size(); ++i) colourSelector.addItem(names[i], i + 1);
    colourSelector.onChange = [this]
    {
        processorRef.setPedalColorId(selectedEffect, colourSelector.getSelectedId());
        refreshTiles();
    };
    addAndMakeVisible(colourSelector);
    colourSelector.setVisible(false);

    for (int i = 0; i < 13; ++i)
    {
        tiles[static_cast<std::size_t>(i)] = std::make_unique<PedalTile>(*this, i);
        addAndMakeVisible(*tiles[static_cast<std::size_t>(i)]);
    }

    // Draw patch leads in a transparent, always-on-top layer. Parent paint()
    // is rendered below child components in JUCE, which allowed pedal artwork
    // to cover the cables even when the geometry was correct.
    patchCableOverlay = std::make_unique<PatchCableOverlay>(*this);
    addAndMakeVisible(*patchCableOverlay);

    const juce::StringArray switchNames {
        "OD", "FUZZ", "CLIP", "CHORUS", "PHASER",
        "RING", "FLANGE", "TREM", "VIBE", "DELAY"
    };
    for (int i = 0; i < static_cast<int>(footswitches.size()); ++i)
    {
        auto& footswitch = footswitches[static_cast<std::size_t>(i)];
        footswitch.setButtonText(switchNames[i]);
        footswitch.setClickingTogglesState(false);
        footswitch.setTooltip("Toggle " + switchNames[i] + " in the signal chain");
        footswitch.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff171923));
        footswitch.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff65418a));
        footswitch.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd8d2df));
        footswitch.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        footswitch.onClick = [this, i]
        {
            const int effect = processorRef.getSlotEffectIndex(i);
            const bool nextState = !processorRef.isSlotEnabled(i);
            processorRef.setSlotEnabled(i, nextState);
            if (effect >= 0) selectEffect(effect);
            refreshTiles();
        };
        addAndMakeVisible(footswitch);
        footswitch.setVisible(false); // Per-slot switches now live directly below the matching MIX knobs.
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
    if (effectId == "fx.mod.aitone-at03") return 2;
    if (effectId == "fx.mod.chorus") return 2; // legacy catalogue compatibility
    if (effectId == "fx.drive.hard-clip") return 3;
    if (effectId == "fx.mod.phaser") return 4;
    if (effectId == "fx.mod.ring-mod") return 5;
    if (effectId == "fx.mod.flanger") return 6;
    if (effectId == "fx.mod.tremolo") return 7;
    if (effectId == "fx.mod.vibrato") return 8;
    if (effectId == "fx.time.delay") return 9;
    if (effectId == "fx.amp.cabinet") return 10;
    if (effectId == "fx.eq.parametric") return 11;
    if (effectId == "fx.dynamics.compressor") return 12;
    return -1;
}

void GBDVPedalboardComponent::selectEffect(int index)
{
    selectedEffect = juce::jlimit(0, 12, index);
    updateDisplayText();
    colourSelector.setSelectedId(processorRef.getPedalColorId(selectedEffect), juce::dontSendNotification);
    refreshTiles();
}

juce::RangedAudioParameter* GBDVPedalboardComponent::getSelectedParameter(int index, int page) const noexcept
{
    const auto id = getSelectedParameterId(index, page);
    return id.isNotEmpty() ? processorRef.getParameterState().getParameter(id) : nullptr;
}

juce::String GBDVPedalboardComponent::getSelectedParameterId(int index, int page) const
{
    if (!processorRef.isEffectInChain(selectedEffect))
        return {};
    const auto ids = parameterIds(selectedEffect);
    // The processor chassis has nine hardware encoders. Keep the lookup
    // stride and bounds aligned with refreshHardwareControls() and the page
    // count calculation so encoders 7-9 receive real APVTS attachments.
    const int parameterIndex = page * 9 + index;
    return index < 0 || index >= 9 || page < 0 || parameterIndex >= ids.size()
        ? juce::String() : ids[parameterIndex];
}

juce::String GBDVPedalboardComponent::getSelectedParameterName(int index, int page) const
{
    if (!processorRef.isEffectInChain(selectedEffect))
        return "--";
    const auto names = parameterNames(selectedEffect);
    const int parameterIndex = page * 9 + index;
    return index >= 0 && index < 9 && page >= 0 && parameterIndex < names.size()
        ? names[parameterIndex] : juce::String("--");
}

int GBDVPedalboardComponent::getSelectedParameterCount() const
{
    return processorRef.isEffectInChain(selectedEffect)
        ? parameterIds(selectedEffect).size() : 0;
}

juce::String GBDVPedalboardComponent::getSelectedEffectName() const { return effectName(selectedEffect); }

int GBDVPedalboardComponent::getLibraryNavigationCount() const noexcept
{
    return static_cast<int>(libraryNavigation.size());
}

int GBDVPedalboardComponent::getLibraryNavigationPosition() const noexcept
{
    return selectedLibraryNavigationPosition;
}

juce::String GBDVPedalboardComponent::getLibraryNavigationLabel() const
{
    if (selectedLibraryNavigationPosition < 0
        || selectedLibraryNavigationPosition >= static_cast<int>(libraryNavigation.size()))
        return "NO LIBRARY ITEMS";
    return libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)].label;
}

int GBDVPedalboardComponent::getLibraryNavigationEffectIndex() const noexcept
{
    if (selectedLibraryNavigationPosition < 0
        || selectedLibraryNavigationPosition >= static_cast<int>(libraryNavigation.size()))
        return -1;

    const auto& item = libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)];
    const auto catalogue = ufx::getEffectCatalogue();

    // A category represents all available effects in that category.
    // Resolve the first effect that is not already present in the chain, so
    // ADD FX remains usable after the category's first device has been added.
    if (item.isCategory)
    {
        for (std::size_t i = 0; i < catalogue.size(); ++i)
        {
            const auto& descriptor = catalogue[i];
            if (!ufx::isEffectAvailable(descriptor)
                || item.label != juce::String(descriptor.category.data()))
                continue;

            const int effectIndex = effectIndexForCatalogueId(static_cast<int>(i) + 1);
            if (effectIndex >= 0 && !processorRef.isEffectInChain(effectIndex))
                return effectIndex;
        }
        return -1;
    }

    if (item.catalogueId <= 0
        || static_cast<std::size_t>(item.catalogueId) > catalogue.size())
        return -1;

    const auto& descriptor = catalogue[static_cast<std::size_t>(item.catalogueId - 1)];
    if (!ufx::isEffectAvailable(descriptor))
        return -1;

    const int effectIndex = effectIndexForCatalogueId(item.catalogueId);
    if (effectIndex < 0 || processorRef.isEffectInChain(effectIndex))
        return -1;

    return effectIndex;
}

void GBDVPedalboardComponent::selectLibraryNavigationPosition(int position)
{
    if (libraryNavigation.empty())
    {
        selectedLibraryNavigationPosition = -1;
        updateLibraryStatus();
        refreshTiles();
        return;
    }
    selectedLibraryNavigationPosition = juce::jlimit(
        0, static_cast<int>(libraryNavigation.size()) - 1, position);
    updateLibraryStatus();
    refreshTiles();
}

int GBDVPedalboardComponent::getLibraryCategoryId() const noexcept
{
    return categorySelector.getSelectedId();
}

juce::String GBDVPedalboardComponent::getLibraryCategoryName() const
{
    return categorySelector.getText();
}

int GBDVPedalboardComponent::getLibraryEffectCount() const noexcept
{
    return static_cast<int>(libraryEffectIds.size());
}

int GBDVPedalboardComponent::getLibraryEffectPosition() const noexcept
{
    return selectedLibraryEffectPosition;
}

juce::String GBDVPedalboardComponent::getLibraryEffectName() const
{
    return librarySelector.getText();
}

int GBDVPedalboardComponent::getLibrarySelectedEffectIndex() const noexcept
{
    return effectIndexForCatalogueId(librarySelector.getSelectedId());
}

int GBDVPedalboardComponent::getChainEffectCount() const noexcept
{
    int count = 0;
    for (const int effect : processorRef.getEffectOrder())
        if (processorRef.isEffectInChain(effect))
            ++count;
    return count;
}

int GBDVPedalboardComponent::getChainEffectPosition() const noexcept
{
    int position = 0;
    for (const int effect : processorRef.getEffectOrder())
    {
        if (!processorRef.isEffectInChain(effect))
            continue;
        if (effect == selectedEffect)
            return position;
        ++position;
    }
    return -1;
}

void GBDVPedalboardComponent::selectChainEffectPosition(int requestedPosition)
{
    std::array<int, 10> chainEffects {};
    int count = 0;
    for (const int effect : processorRef.getEffectOrder())
        if (processorRef.isEffectInChain(effect) && count < static_cast<int>(chainEffects.size()))
            chainEffects[static_cast<std::size_t>(count++)] = effect;

    if (count == 0)
    {
        selectedEffect = 0;
        updateDisplayText();
        refreshTiles();
        return;
    }

    const int safePosition = juce::jlimit(0, count - 1, requestedPosition);
    selectEffect(chainEffects[static_cast<std::size_t>(safePosition)]);
}

void GBDVPedalboardComponent::setLibraryCategoryId(int categoryId)
{
    const int safeCategory = juce::jlimit(1, 11, categoryId);
    if (categorySelector.getSelectedId() != safeCategory)
        categorySelector.setSelectedId(safeCategory, juce::sendNotificationSync);
    else
        rebuildLibrary();
}

void GBDVPedalboardComponent::selectLibraryEffectPosition(int position)
{
    const int count = static_cast<int>(libraryEffectIds.size());
    if (count <= 0)
    {
        selectedLibraryEffectPosition = -1;
        librarySelector.setSelectedId(0, juce::dontSendNotification);
        updateLibraryStatus();
        return;
    }

    const int safePosition = juce::jlimit(0, count - 1, position);
    const int catalogueId = libraryEffectIds[static_cast<std::size_t>(safePosition)];
    if (catalogueId <= 0)
        return;

    selectedLibraryEffectPosition = safePosition;
    librarySelector.setSelectedId(catalogueId, juce::dontSendNotification);
    // Library browsing must never change the effect currently selected in
    // the active signal chain. The dedicated CHAIN SELECT encoder owns that.
    updateLibraryStatus();
}

void GBDVPedalboardComponent::addSelectedLibraryEffect()
{
    const int effect = getLibraryNavigationEffectIndex();
    if (effect < 0)
    {
        libraryStatus.setText("NO EFFECTS HERE",
                              juce::dontSendNotification);
        return;
    }

    if (!processorRef.isEffectInChain(effect) && getChainEffectCount() >= 10)
    {
        libraryStatus.setText("PEDALBOARD FULL",
                              juce::dontSendNotification);
        return;
    }

    processorRef.setEffectInChain(effect, true);
    if (processorRef.isEffectInChain(effect))
    {
        selectEffect(effect);
        libraryStatus.setText("ADDED  /  " + effectName(effect),
                              juce::dontSendNotification);
    }
    else
    {
        libraryStatus.setText("COULD NOT ADD PEDAL",
                              juce::dontSendNotification);
    }
    refreshTiles();
}

void GBDVPedalboardComponent::removeSelectedEffectFromChain()
{
    if (!processorRef.isEffectInChain(selectedEffect))
        return;

    processorRef.setEffectInChain(selectedEffect, false);

    const auto order = processorRef.getEffectOrder();
    const auto next = std::find_if(order.begin(), order.end(),
        [this](int effect) { return processorRef.isEffectInChain(effect); });
    if (next != order.end())
        selectEffect(*next);
    else
    {
        selectedEffect = 0;
        updateDisplayText();
        refreshTiles();
    }
}

void GBDVPedalboardComponent::moveSelectedEffectFromHardware(int direction)
{
    moveSelectedEffect(direction);
}

void GBDVPedalboardComponent::moveSelectedEffect(int direction)
{
    if (direction == 0)
        return;

    const auto order = processorRef.getEffectOrder();
    int selectedPosition = -1;
    int activeCount = 0;
    for (const int effect : order)
    {
        if (!processorRef.isEffectInChain(effect))
            continue;
        if (effect == selectedEffect)
            selectedPosition = activeCount;
        ++activeCount;
    }

    if (selectedPosition < 0 || activeCount < 2)
        return;

    const int targetPosition = selectedPosition + (direction < 0 ? -1 : 1);
    if (targetPosition < 0 || targetPosition >= activeCount)
        return;

    // Processor moves the pedal, its MIX value and its bypass switch as one unit.
    if (processorRef.moveEffectInChain(selectedPosition, targetPosition))
        refreshTiles();
}

void GBDVPedalboardComponent::selectEffectByIndex(int index)
{
    selectEffect(index);
}

void GBDVPedalboardComponent::selectNextEffect(int direction)
{
    const auto order = processorRef.getEffectOrder();
    std::array<int, 10> active {};
    int count = 0;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect) && count < static_cast<int>(active.size()))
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
    sectionTitle.setText(modularRack ? "MODULAR RACK"
                                     : "PEDALBOARD",
                         juce::dontSendNotification);
    updateDisplayText();
    repaint();
    for (auto& tile : tiles) if (tile) tile->repaint();
    refreshTiles();
}

void GBDVPedalboardComponent::setDisplayPage(int direction)
{
    displayPage = (displayPage + (direction < 0 ? 5 : 1)) % 6;
    updateDisplayText();
    resized();
    repaint();
}

void GBDVPedalboardComponent::stepDisplayPage(int direction)
{
    setDisplayPage(direction);
}

void GBDVPedalboardComponent::selectDisplayPage(int page)
{
    displayPage = juce::jlimit(0, 5, page);
    updateDisplayText();
    resized();
    repaint();
}

void GBDVPedalboardComponent::updateMeterTelemetry(float leftPeak, float rightPeak)
{
    const auto safePeak = [](float value) noexcept
    {
        return std::isfinite(value) ? juce::jlimit(0.0f, 4.0f, value) : 0.0f;
    };
    displayPeakLeft = juce::jmax(safePeak(leftPeak), displayPeakLeft * 0.84f);
    displayPeakRight = juce::jmax(safePeak(rightPeak), displayPeakRight * 0.84f);
    if (displayPage == 4)
        updateDisplayText();
    // The compact stereo meter is also visible on the pedalboard home page.
    repaint();
}

void GBDVPedalboardComponent::updateSpectrumTelemetry()
{
    constexpr int fftSize = spectrumFftSize;
    const bool hasSamples = processorRef.copyLatestSpectrumSamples(
        spectrumInput.data(), fftSize);

    if (hasSamples)
    {
        for (int i = 0; i < fftSize; ++i)
        {
            const float phase = static_cast<float>(i)
                / static_cast<float>(fftSize - 1);
            const float window = 0.5f - 0.5f
                * std::cos(juce::MathConstants<float>::twoPi * phase);
            spectrumFftData[static_cast<std::size_t>(i)] = std::complex<float>(
                spectrumInput[static_cast<std::size_t>(i)] * window, 0.0f);
        }

        // Compact in-place radix-2 FFT keeps the real spectrum analysis small
        // without pulling the full JUCE FFT implementation into the VST3.
        for (unsigned int i = 1, j = 0; i < static_cast<unsigned int>(fftSize); ++i)
        {
            unsigned int bit = static_cast<unsigned int>(fftSize) >> 1;
            for (; (j & bit) != 0; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(spectrumFftData[i], spectrumFftData[j]);
        }

        for (unsigned int length = 2; length <= static_cast<unsigned int>(fftSize); length <<= 1)
        {
            const float angle = -juce::MathConstants<float>::twoPi
                / static_cast<float>(length);
            const std::complex<float> step(std::cos(angle), std::sin(angle));
            const unsigned int halfLength = length >> 1;
            for (unsigned int offset = 0; offset < static_cast<unsigned int>(fftSize); offset += length)
            {
                std::complex<float> rotation(1.0f, 0.0f);
                for (unsigned int j = 0; j < halfLength; ++j)
                {
                    const auto even = spectrumFftData[offset + j];
                    const auto odd = spectrumFftData[offset + j + halfLength] * rotation;
                    spectrumFftData[offset + j] = even + odd;
                    spectrumFftData[offset + j + halfLength] = even - odd;
                    rotation *= step;
                }
            }
        }

        const double sampleRate = processorRef.getSampleRate() > 0.0
            ? processorRef.getSampleRate() : 44100.0;
        const double minFrequency = 35.0;
        const double maxFrequency = juce::jmax(
            minFrequency * 1.1, juce::jmin(18000.0, sampleRate * 0.48));
        for (std::size_t band = 0; band < spectrumBands.size(); ++band)
        {
            const double lowerRatio = static_cast<double>(band)
                / static_cast<double>(spectrumBands.size());
            const double upperRatio = static_cast<double>(band + 1)
                / static_cast<double>(spectrumBands.size());
            const double lowFrequency = minFrequency
                * std::pow(maxFrequency / minFrequency, lowerRatio);
            const double highFrequency = minFrequency
                * std::pow(maxFrequency / minFrequency, upperRatio);
            const int firstBin = juce::jlimit(1, fftSize / 2 - 1,
                static_cast<int>(std::floor(lowFrequency * fftSize / sampleRate)));
            const int lastBin = juce::jlimit(firstBin + 1, fftSize / 2,
                static_cast<int>(std::ceil(highFrequency * fftSize / sampleRate)));

            float magnitude = 0.0f;
            for (int bin = firstBin; bin < lastBin; ++bin)
                magnitude = juce::jmax(magnitude,
                    std::abs(spectrumFftData[static_cast<std::size_t>(bin)]));

            const float amplitude = magnitude * (4.0f / static_cast<float>(fftSize));
            const float decibels = amplitude > 1.0e-6f
                ? 20.0f * std::log10(amplitude) : -120.0f;
            const float level = juce::jlimit(0.0f, 1.0f,
                (decibels + 72.0f) / 72.0f);
            auto& smoothed = spectrumBands[band];
            smoothed = juce::jmax(level, smoothed * 0.78f);
        }
    }
    else
    {
        for (auto& band : spectrumBands)
            band *= 0.78f;
    }

    if (displayPage == 5)
    {
        updateDisplayText();
        repaint();
    }
}

void GBDVPedalboardComponent::updateDisplayText()
{
    const juce::String workspace = modularRack ? "MODULAR RACK" : "PEDALBOARD";
    juce::String pageText;

    switch (displayPage)
    {
        case 0:
            pageText = "SIGNAL FLOW";
            break;
        case 1:
            if (selectedLibraryNavigationPosition >= 0
                && selectedLibraryNavigationPosition < static_cast<int>(libraryNavigation.size()))
            {
                const auto& item = libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)];
                pageText = "LIBRARY  •  " + item.label.toUpperCase();
            }
            else
                pageText = "LIBRARY  •  NO MATCHES";
            break;
        case 2:
            pageText = "CHAIN  •  " + effectName(selectedEffect).toUpperCase();
            break;
        case 3:
            pageText = "DSP STATUS";
            break;
        case 4:
            pageText = "VU METER";
            break;
        default:
            pageText = "SPECTRUM";
            break;
    }

    displayLabel.setText(workspace + "  •  " + pageText, juce::dontSendNotification);
}

void GBDVPedalboardComponent::rebuildLibrary()
{
    const auto catalogue = ufx::getEffectCatalogue();
    std::vector<const ufx::EffectDescriptor*> matches(catalogue.size());
    const auto query = librarySearch.getText().trim().toStdString();
    const auto matchCount = ufx::searchEffects(
        query, std::span<const ufx::EffectDescriptor*>(matches.data(), matches.size()));

    const int previousCatalogueId = selectedLibraryNavigationPosition >= 0
        && selectedLibraryNavigationPosition < static_cast<int>(libraryNavigation.size())
        && !libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)].isCategory
        ? libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)].catalogueId : 0;
    const auto previousLabel = getLibraryNavigationLabel();

    libraryNavigation.clear();
    for (std::size_t position = 0; position < ufx::getLibraryNavigationEntryCount(); ++position)
    {
        ufx::LibraryNavigationEntry entry;
        if (!ufx::getLibraryNavigationEntry(position, entry)) continue;

        if (entry.kind == ufx::LibraryEntryKind::category)
        {
            int firstAvailableCatalogueId = 0;
            for (std::size_t i = 0; i < matchCount; ++i)
            {
                if (matches[i] == nullptr || matches[i]->category != entry.category
                    || !ufx::isEffectAvailable(*matches[i]))
                    continue;

                const int catalogueIndex = static_cast<int>(matches[i] - catalogue.data());
                const int catalogueId = catalogueIndex + 1;
                const int mappedEffectIndex = effectIndexForCatalogueId(catalogueId);
                // Chorus and tremolo are one physical AT-03 modulation pedal.
                // Keep the old tremolo processor index for preset compatibility,
                // but do not offer it as a second pedal in the effect library.
                if (mappedEffectIndex >= 0 && mappedEffectIndex != 7)
                {
                    firstAvailableCatalogueId = catalogueId;
                    break;
                }
            }
            if (firstAvailableCatalogueId > 0)
                libraryNavigation.push_back({ true, firstAvailableCatalogueId,
                    juce::String(entry.category.data()) });
            continue;
        }

        if (entry.effect == nullptr || !ufx::isEffectAvailable(*entry.effect))
            continue;

        const int catalogueIndex = static_cast<int>(entry.effect - catalogue.data());
        const int mappedEffectIndex = effectIndexForCatalogueId(catalogueIndex + 1);
        if (mappedEffectIndex < 0 || mappedEffectIndex == 7)
            continue;

        const auto matchEnd = matches.begin() + static_cast<std::ptrdiff_t>(matchCount);
        if (std::find(matches.begin(), matchEnd, entry.effect) == matchEnd) continue;

        const int catalogueId = static_cast<int>(entry.effect - catalogue.data()) + 1;
        const auto statusLabel = entry.effect->status == ufx::EffectStatus::tested
            ? "TESTED" : entry.effect->status == ufx::EffectStatus::implemented
                ? "IMPLEMENTED" : entry.effect->status == ufx::EffectStatus::inDevelopment
                    ? "IN DEVELOPMENT" : "PLANNED";
        libraryNavigation.push_back({ false, catalogueId,
            juce::String(entry.effect->name.data()) + "  •  " + statusLabel });
    }

    selectedLibraryNavigationPosition = -1;
    for (std::size_t i = 0; i < libraryNavigation.size(); ++i)
    {
        const auto& item = libraryNavigation[i];
        if ((!item.isCategory && previousCatalogueId > 0 && item.catalogueId == previousCatalogueId)
            || (item.isCategory && previousCatalogueId == 0 && item.label == previousLabel))
        { selectedLibraryNavigationPosition = static_cast<int>(i); break; }
    }
    if (selectedLibraryNavigationPosition < 0 && !libraryNavigation.empty())
        selectedLibraryNavigationPosition = 0;

    updateLibraryStatus();
}

void GBDVPedalboardComponent::updateLibraryStatus()
{
    if (selectedLibraryNavigationPosition < 0
        || selectedLibraryNavigationPosition >= static_cast<int>(libraryNavigation.size()))
    {
        libraryStatus.setText("NO MATCHES", juce::dontSendNotification);
        updateDisplayText();
        return;
    }

    const auto& item = libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)];
    const auto selectedName = item.label.toUpperCase();

    if (item.isCategory)
        libraryStatus.setText("CATEGORY  •  " + selectedName, juce::dontSendNotification);
    else if (getLibraryNavigationEffectIndex() >= 0)
        libraryStatus.setText("SELECTED  •  " + selectedName, juce::dontSendNotification);
    else
        libraryStatus.setText("COMING SOON  •  " + selectedName, juce::dontSendNotification);

    updateDisplayText();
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
    const auto slotOrder = processorRef.getEffectOrder();
    int selectedActivePosition = -1;
    int activeEffectCount = 0;
    for (const int effect : slotOrder)
    {
        if (!processorRef.isEffectInChain(effect))
            continue;
        if (effect == selectedEffect)
            selectedActivePosition = activeEffectCount;
        ++activeEffectCount;
    }
    moveEarlierButton.setEnabled(selectedActivePosition > 0);
    moveLaterButton.setEnabled(selectedActivePosition >= 0
        && selectedActivePosition + 1 < activeEffectCount);
    static const juce::StringArray shortNames {
        "OD", "FUZZ", "AT-03", "CLIP", "PHASER",
        "RING", "FLANGE", "TREM*", "VIBE", "DELAY", "CAB", "EQ", "COMP"
    };
    for (int slot = 0; slot < 10; ++slot)
    {
        const int effect = slotOrder[static_cast<std::size_t>(slot)];
        auto& button = footswitches[static_cast<std::size_t>(slot)];
        const bool occupied = processorRef.isEffectInChain(effect);
        button.setEnabled(occupied);
        button.setButtonText("S" + juce::String(slot + 1) + " "
            + (occupied ? shortNames[juce::jlimit(0, 12, effect)] : juce::String("EMPTY")));
        button.setTooltip(occupied
            ? "Slot " + juce::String(slot + 1) + " / " + effectName(effect)
                + " — toggle this chain position"
            : "Slot " + juce::String(slot + 1) + " is empty — add an effect from the library");
        button.setToggleState(occupied && processorRef.isSlotEnabled(slot), juce::dontSendNotification);
        button.setColour(juce::TextButton::buttonOnColourId,
                         pedalColour(processorRef.getPedalColorId(effect)).withAlpha(0.90f));
    }
    const int libraryIndex = getLibraryNavigationEffectIndex();
    addButton.setEnabled(libraryIndex >= 0 && !processorRef.isEffectInChain(libraryIndex));
    resized();
    // Keep the cable layer above every pedal tile after bounds/order changes.
    if (patchCableOverlay != nullptr)
    {
        patchCableOverlay->setBounds(getLocalBounds());
        patchCableOverlay->toFront(false);
        patchCableOverlay->repaint();
    }
    repaint();
}

void GBDVPedalboardComponent::paintPatchCables(juce::Graphics& g)
{
    // Cables are part of the physical pedalboard surface in both chassis
    // presentation modes. Hide them only when another OLED page is active.
    if (displayPage != 0)
        return;

    // Patch leads follow the actual processor order. The pedal grid is
    // serpentine, so row transitions stay on the same side and never cross
    // the other pedals. Cables are painted underneath the pedal tiles.
    const auto cableEffectOrder = processorRef.getEffectOrder();
    juce::Array<juce::Rectangle<float>> activePedals;
    for (const int effect : cableEffectOrder)
    {
        if (!juce::isPositiveAndBelow(effect, static_cast<int>(tiles.size()))
            || !processorRef.isEffectInChain(effect))
            continue;

        const auto& tile = tiles[static_cast<std::size_t>(effect)];
        if (tile == nullptr || !tile->isVisible())
            continue;

        const auto tileBounds = tile->getBounds().toFloat();
        if (!tileBounds.isEmpty())
            activePedals.add(tileBounds);
    }

    // A lead is meaningful only when at least two pedals are on the board.
    if (activePedals.size() < 2)
        return;

    const float cableWidth = juce::jlimit(3.2f, 6.0f,
        static_cast<float>(getWidth()) / 145.0f);
    const auto drawPatchLead = [&g, cableWidth]
        (juce::Point<float> from, juce::Point<float> to, bool vertical)
    {
        juce::Path lead;
        lead.startNewSubPath(from);
        if (vertical)
        {
            const float bend = juce::jmax(5.0f, std::abs(to.y - from.y) * 0.48f);
            lead.cubicTo(from.x, from.y + bend, to.x, to.y - bend, to.x, to.y);
        }
        else
        {
            const float bend = juce::jmax(5.0f, std::abs(to.x - from.x) * 0.48f);
            const float direction = to.x > from.x ? 1.0f : -1.0f;
            lead.cubicTo(from.x + direction * bend, from.y,
                         to.x - direction * bend, to.y, to.x, to.y);
        }
        // Layered red instrument cable: dark rubber shadow, deep crimson
        // jacket and a narrow reflected highlight so it remains visible on
        // both dark and illuminated pedal skins.
        g.setColour(juce::Colours::black.withAlpha(0.94f));
        g.strokePath(lead, juce::PathStrokeType(cableWidth + 3.2f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xff5b101b));
        g.strokePath(lead, juce::PathStrokeType(cableWidth + 0.8f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xffd52b45));
        g.strokePath(lead, juce::PathStrokeType(cableWidth,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xffff9aa4).withAlpha(0.82f));
        g.strokePath(lead, juce::PathStrokeType(juce::jmax(1.0f, cableWidth * 0.17f),
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float plugRadius = cableWidth * 1.15f;
        for (const auto point : { from, to })
        {
            g.setColour(juce::Colours::black.withAlpha(0.96f));
            g.fillEllipse(point.x - plugRadius * 1.12f, point.y - plugRadius * 1.12f,
                          plugRadius * 2.24f, plugRadius * 2.24f);
            g.setColour(juce::Colour(0xffaeb3ba));
            g.drawEllipse(point.x - plugRadius * 0.78f, point.y - plugRadius * 0.78f,
                          plugRadius * 1.56f, plugRadius * 1.56f,
                          juce::jmax(1.0f, cableWidth * 0.22f));
            g.setColour(juce::Colour(0xffffa0a8).withAlpha(0.9f));
            g.fillEllipse(point.x - plugRadius * 0.22f, point.y - plugRadius * 0.22f,
                          plugRadius * 0.44f, plugRadius * 0.44f);
        }
    };

    for (int i = 0; i + 1 < activePedals.size(); ++i)
    {
        const auto fromBounds = activePedals.getReference(i);
        const auto toBounds = activePedals.getReference(i + 1);
        const bool nextRow = std::abs(fromBounds.getCentreY() - toBounds.getCentreY())
            > fromBounds.getHeight() * 0.5f;
        // Put both jack centres just outside the pedal silhouettes. The
        // parent draws leads before child tiles, so endpoints inside the tile
        // bounds were previously covered by the artwork and looked unplugged.
        // Keep the plugs close to the pedal edges so a clearly visible
        // length of cable remains exposed in the inter-pedal channel.
        const float jackOffset = juce::jmax(3.0f, cableWidth * 0.72f);
        if (nextRow)
            drawPatchLead({ fromBounds.getCentreX(), fromBounds.getBottom() + jackOffset },
                          { toBounds.getCentreX(), toBounds.getY() - jackOffset }, true);
        else if (toBounds.getCentreX() > fromBounds.getCentreX())
            drawPatchLead({ fromBounds.getRight() + jackOffset, fromBounds.getCentreY() },
                          { toBounds.getX() - jackOffset, toBounds.getCentreY() }, false);
        else
            drawPatchLead({ fromBounds.getX() - jackOffset, fromBounds.getCentreY() },
                          { toBounds.getRight() + jackOffset, toBounds.getCentreY() }, false);
    }


}

void GBDVPedalboardComponent::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2);
    const int skin = processorRef.getUiSkinId();
    const auto baseAccent = skin == 1 ? juce::Colour(0xffc3cbd3)
        : skin == 3 ? juce::Colour(0xffb77aff)
        : skin == 4 ? juce::Colour(0xff70e5ac)
        : skin == 5 ? juce::Colour(0xffff3658)
        : skin == 6 ? juce::Colour(0xffffd34e)
        : skin == 7 ? juce::Colour(0xff49d8e8)
        : skin == 8 ? juce::Colour(0xffd6a56c)
        : skin == 11 ? juce::Colour(0xff68a8e8)
        : skin == 12 ? juce::Colour(0xffc7a6a8)
        : skin == 13 ? juce::Colour(0xffa53d58)
        : skin == 14 ? juce::Colour(0xffe34c53)
        : skin == 15 ? juce::Colour(0xffff71b7)
        : skin == 16 ? juce::Colour(0xff55c9f2)
        : skin == 17 ? juce::Colour(0xffd5d9de)
        : skin == 18 ? juce::Colour(0xff8c79c8)
        : skin == 19 ? juce::Colour(0xffd9c09a)
        : skin == 20 ? juce::Colour(0xffd7dce5)
        : skin == 21 ? juce::Colour(0xffff783d)
        : skin == 22 ? juce::Colour(0xffb7d4d8)
        : skin == 23 ? juce::Colour(0xffb3a5b8)
        : skin == 24 ? juce::Colour(0xffd5a5b2)
        : skin == 25 ? juce::Colour(0xffff6d8d)
        : skin == 26 ? juce::Colour(0xfff0a8ff)
        : skin == 27 ? juce::Colour(0xff57dbe6)
        : skin == 28 ? juce::Colour(0xffd17c54)
        : juce::Colour(0xffff786e);
    const auto accent = accentOverride.isTransparent() ? baseAccent : accentOverride;
    const auto screenAccent = accent;
    const auto top = modularRack ? juce::Colour(0xff252333)
        : (skin >= 29 && skin <= 182) ? accent.darker(0.76f)
        : skin == 9 ? juce::Colour(0xff090514)
        : skin == 10 ? juce::Colour(0xff303941)
        : skin == 3 ? juce::Colour(0xff241333)
        : skin == 5 ? juce::Colour(0xff28101a)
        : skin == 6 ? juce::Colour(0xff302020)
        : skin == 7 ? juce::Colour(0xff10252d)
        : skin == 8 ? juce::Colour(0xff282117)
        : skin == 11 ? juce::Colour(0xff162238)
        : skin == 12 ? juce::Colour(0xff28121b)
        : skin == 13 ? juce::Colour(0xff21131b)
        : skin == 14 ? juce::Colour(0xff32111b)
        : skin == 15 ? juce::Colour(0xff322035)
        : skin == 16 ? juce::Colour(0xff0a1930)
        : skin == 17 ? juce::Colour(0xff171d25)
        : skin == 18 ? juce::Colour(0xff1d1530)
        : skin == 19 ? juce::Colour(0xff2a1c19)
        : skin == 20 ? juce::Colour(0xff1e1e25)
        : skin == 21 ? juce::Colour(0xff392018)
        : skin == 22 ? juce::Colour(0xff1b252b)
        : skin == 23 ? juce::Colour(0xff252126)
        : skin == 24 ? juce::Colour(0xff252a34)
        : skin == 25 ? juce::Colour(0xff3b1b2b)
        : skin == 26 ? juce::Colour(0xff29234a)
        : skin == 27 ? juce::Colour(0xff1c2450)
        : skin == 28 ? juce::Colour(0xff292e30)
        : juce::Colour(0xff171b22);
    const auto bottom = modularRack ? juce::Colour(0xff0d1019)
        : (skin >= 29 && skin <= 182) ? accent.darker(0.94f)
        : skin == 9 ? juce::Colour(0xff010207)
        : skin == 10 ? juce::Colour(0xff0a0f14)
        : skin == 5 ? juce::Colour(0xff090609)
        : skin == 6 ? juce::Colour(0xff120b0b)
        : skin == 7 ? juce::Colour(0xff071014)
        : skin == 8 ? juce::Colour(0xff0c0a08)
        : skin == 11 ? juce::Colour(0xff050912)
        : skin == 12 ? juce::Colour(0xff090609)
        : skin == 13 ? juce::Colour(0xff050508)
        : skin == 14 ? juce::Colour(0xff10070b)
        : skin == 15 ? juce::Colour(0xff100911)
        : skin == 16 ? juce::Colour(0xff02050c)
        : skin == 17 ? juce::Colour(0xff05070b)
        : skin == 18 ? juce::Colour(0xff060510)
        : skin == 19 ? juce::Colour(0xff0a0808)
        : skin == 20 ? juce::Colour(0xff060609)
        : skin == 21 ? juce::Colour(0xff100905)
        : skin == 22 ? juce::Colour(0xff060b0e)
        : skin == 23 ? juce::Colour(0xff070709)
        : skin == 24 ? juce::Colour(0xff080a10)
        : skin == 25 ? juce::Colour(0xff10090e)
        : skin == 26 ? juce::Colour(0xff0b0a1a)
        : skin == 27 ? juce::Colour(0xff070b19)
        : skin == 28 ? juce::Colour(0xff0a0b0b)
        : juce::Colour(0xff080b10);
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillRoundedRectangle(b.translated(0, 4), modularRack ? 7.0f : 13.0f);
    g.setGradientFill(juce::ColourGradient(top.brighter(0.12f), b.getTopLeft(), bottom, b.getBottomRight(), false));
    g.fillRoundedRectangle(b, modularRack ? 7.0f : 13.0f);
    g.setColour(juce::Colours::white.withAlpha(0.12f));
    g.drawRoundedRectangle(b.reduced(1.0f), modularRack ? 6.0f : 12.0f, 1.0f);
    g.setColour(screenAccent.withAlpha(0.68f));
    g.drawRoundedRectangle(b, modularRack ? 7.0f : 13.0f, 1.3f);

    auto cab = cabinetBounds.toFloat();
    if (!cab.isEmpty())
    {
        g.setColour(juce::Colours::black.withAlpha(0.76f));
        g.fillRoundedRectangle(cab.translated(0.0f, 3.0f), 7.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff343b48),
            cab.getTopLeft(), juce::Colour(0xff090b12), cab.getBottomRight(), false));
        g.fillRoundedRectangle(cab, 7.0f);
        g.setColour(screenAccent.withAlpha(0.70f));
        g.drawRoundedRectangle(cab, 7.0f, 1.1f);
        for (int speaker = 0; speaker < 2; ++speaker)
        {
            const float diameter = juce::jmin(22.0f, cab.getWidth() * 0.34f);
            const float x = cab.getCentreX() - diameter * 0.5f;
            const float y = cab.getY() + 9.0f + speaker * (diameter + 5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.86f));
            g.fillEllipse(x, y, diameter, diameter);
            g.setColour(screenAccent.withAlpha(0.35f));
            g.drawEllipse(x + 2.0f, y + 2.0f, diameter - 4.0f, diameter - 4.0f, 1.0f);
            g.setColour(juce::Colours::white.withAlpha(0.16f));
            g.fillEllipse(x + diameter * 0.38f, y + diameter * 0.38f,
                          diameter * 0.24f, diameter * 0.24f);
        }
        g.setColour(screenAccent.withBrightness(juce::jmax(0.90f, screenAccent.getBrightness())));
        g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
        g.drawFittedText("AMP / CAB", cab.toNearestInt().withTrimmedTop(
            juce::jmax(0, juce::roundToInt(cab.getHeight() - 13.0f))), juce::Justification::centred, 1);
    }

    // Five real OLED pages share one framed display. VU and Spectrum draw
    // measured post-chain telemetry; the other pages expose library, chain and
    // engine state without changing the audio graph.
    auto screen = oledBounds.toFloat();
    if (screen.isEmpty())
        screen = displayLabel.getBounds().toFloat().expanded(3.0f, 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.fillRoundedRectangle(screen.translated(0.0f, 2.0f), 5.0f);
    g.setGradientFill(juce::ColourGradient(screenAccent.withAlpha(0.30f), screen.getTopLeft(),
        juce::Colour(0xff03050a), screen.getBottomRight(), false));
    g.fillRoundedRectangle(screen, 5.0f);
    g.setColour(screenAccent.withAlpha(0.72f));
    g.drawRoundedRectangle(screen, 5.0f, 1.1f);

    auto content = screen.withTrimmedTop(
        juce::jmax(0.0f, static_cast<float>(displayLabel.getBottom()) - screen.getY() + 2.0f))
        .reduced(8.0f, 2.0f);
    content.setBottom(juce::jmin(content.getBottom(), screen.getBottom() - 7.0f));
    const auto textColour = screenAccent.withBrightness(juce::jmax(0.88f, screenAccent.getBrightness()));
    const auto mutedColour = textColour.withAlpha(0.76f);
    const auto smallBold = juce::Font(juce::FontOptions(12.2f).withStyle("Bold"));
    const auto normalFont = juce::Font(juce::FontOptions(13.5f).withStyle("Bold"));

    if (displayPage == 0)
    {
        libraryActionBounds = {};
        const int installedCount = getChainEffectCount();
        g.setColour(textColour);
        g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
        auto statusRow = content.removeFromTop(15.0f).toNearestInt();
        auto meterArea = statusRow.removeFromRight(104);
        g.setColour(textColour);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText(installedCount == 0 ? "EMPTY PEDALBOARD  /  ADD EFFECTS FROM THE LIBRARY"
            : "SIGNAL FLOW  /  " + juce::String(installedCount) + " ACTIVE PEDALS",
            statusRow, juce::Justification::centredLeft, false);
        for (int channel = 0; channel < 2; ++channel)
        {
            const float peak = channel == 0 ? displayPeakLeft : displayPeakRight;
            const int y = meterArea.getY() + 2 + channel * 7;
            g.setColour(mutedColour);
            g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
            g.drawText(channel == 0 ? "L" : "R",
                juce::Rectangle<int>(meterArea.getX(), y, 8, 6),
                juce::Justification::centredLeft, false);
            auto meterBar = juce::Rectangle<float>(
                static_cast<float>(meterArea.getX() + 10), static_cast<float>(y + 1),
                88.0f, 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.13f));
            g.fillRoundedRectangle(meterBar, 1.5f);
            const float level = juce::jlimit(0.0f, 1.0f, peak);
            if (level > 0.0f)
            {
                g.setColour(level > 0.92f ? juce::Colour(0xffff655e) : accent);
                g.fillRoundedRectangle(meterBar.withWidth(meterBar.getWidth() * level), 1.5f);
            }
        }
    }
    else if (displayPage == 1)
    {
        libraryActionBounds = {};
        const bool hasSelection = selectedLibraryNavigationPosition >= 0
            && selectedLibraryNavigationPosition < static_cast<int>(libraryNavigation.size());
        const LibraryNavigationItem* item = hasSelection
            ? &libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)] : nullptr;

        if (item != nullptr && !item->isCategory && item->catalogueId > 0)
        {
            const auto catalogue = ufx::getEffectCatalogue();
            const auto catalogueIndex = static_cast<std::size_t>(item->catalogueId - 1);
            if (catalogueIndex < catalogue.size())
            {
                const auto& descriptor = catalogue[catalogueIndex];
                const int effectIndex = getLibraryNavigationEffectIndex();
                const bool available = ufx::isEffectAvailable(descriptor);
                const bool inserted = effectIndex >= 0 && processorRef.isEffectInChain(effectIndex);
                const auto category = juce::String(descriptor.category.data(),
                    static_cast<int>(descriptor.category.size())).toUpperCase();
                const auto name = juce::String(descriptor.name.data(),
                    static_cast<int>(descriptor.name.size()));
                const auto description = juce::String(descriptor.description.data(),
                    static_cast<int>(descriptor.description.size()));

                auto pedalBounds = content.removeFromLeft(
                    juce::jlimit(112.0f, 148.0f, content.getWidth() * 0.24f)).reduced(2.0f, 1.0f);
                const auto pedalAccent = pedalColour((item->catalogueId - 1) % 8 + 1);
                g.setColour(juce::Colours::black.withAlpha(0.55f));
                g.fillRoundedRectangle(pedalBounds.translated(0.0f, 2.0f), 4.0f);
                g.setGradientFill(juce::ColourGradient(pedalAccent.brighter(0.55f),
                    pedalBounds.getTopLeft(), pedalAccent.darker(0.82f),
                    pedalBounds.getBottomRight(), false));
                g.fillRoundedRectangle(pedalBounds, 4.0f);
                g.setColour(juce::Colours::white.withAlpha(0.25f));
                g.drawRoundedRectangle(pedalBounds.reduced(1.0f), 3.0f, 0.9f);
                g.setColour(juce::Colours::black.withAlpha(0.42f));
                g.fillRoundedRectangle(pedalBounds.reduced(4.0f, 3.0f), 2.5f);

                auto face = pedalBounds.reduced(7.0f, 5.0f);
                auto titleStrip = face.removeFromTop(13.0f);
                g.setColour(textColour);
                g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
                g.drawFittedText(name.toUpperCase(), titleStrip.toNearestInt(),
                    juce::Justification::centred, 1);

                const int controlCount = 1 + ((item->catalogueId + 1) % 3);
                const float controlAreaWidth = face.getWidth();
                for (int control = 0; control < controlCount; ++control)
                {
                    const float diameter = juce::jmin(13.0f,
                        (controlAreaWidth - 8.0f) / static_cast<float>(controlCount));
                    const float x = face.getX() + 4.0f
                        + static_cast<float>(control) * (controlAreaWidth / static_cast<float>(controlCount))
                        + (controlAreaWidth / static_cast<float>(controlCount) - diameter) * 0.5f;
                    const float y = face.getY() + 2.0f;
                    g.setColour(juce::Colours::black.withAlpha(0.76f));
                    g.fillEllipse(x - 0.8f, y + 1.2f, diameter + 1.6f, diameter + 1.6f);
                    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffc7c9d0),
                        x, y, juce::Colour(0xff22232b), x + diameter, y + diameter, false));
                    g.fillEllipse(x, y, diameter, diameter);
                    g.setColour(juce::Colours::white.withAlpha(0.55f));
                    g.drawEllipse(x + 0.6f, y + 0.6f, diameter - 1.2f, diameter - 1.2f, 0.7f);
                    const float angle = -1.0f + 0.48f * static_cast<float>((item->catalogueId + control) % 5);
                    g.setColour(juce::Colours::black.withAlpha(0.9f));
                    g.drawLine(x + diameter * 0.5f, y + diameter * 0.5f,
                        x + diameter * 0.5f + std::sin(angle) * diameter * 0.30f,
                        y + diameter * 0.5f - std::cos(angle) * diameter * 0.30f, 1.0f);
                }

                const float ledSize = 4.0f;
                g.setColour(available ? juce::Colour(0xff8dffbd) : juce::Colour(0xffffb36b));
                g.fillEllipse(pedalBounds.getRight() - 10.0f, pedalBounds.getY() + 6.0f,
                              ledSize, ledSize);
                const float footSize = juce::jmin(13.0f, pedalBounds.getHeight() * 0.24f);
                const float footX = pedalBounds.getCentreX() - footSize * 0.5f;
                const float footY = pedalBounds.getBottom() - footSize - 5.0f;
                g.setColour(juce::Colours::black.withAlpha(0.86f));
                g.fillEllipse(footX - 1.0f, footY + 1.0f, footSize + 2.0f, footSize + 2.0f);
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xffc5c7ce),
                    footX, footY, juce::Colour(0xff3a3b43),
                    footX + footSize, footY + footSize, false));
                g.fillEllipse(footX, footY, footSize, footSize);

                content.removeFromLeft(7.0f);
                auto details = content;
                auto action = details.removeFromRight(juce::jmin(112.0f, details.getWidth() * 0.27f));
                action = action.withHeight(juce::jmin(24.0f, action.getHeight()))
                    .withY(details.getCentreY() - juce::jmin(24.0f, details.getHeight()) * 0.5f);
                libraryActionBounds = action;
                const auto actionText = !available ? "COMING SOON"
                    : inserted ? "REMOVE  −" : "ADD  +";
                g.setColour(!available ? juce::Colour(0xff4a4145)
                    : inserted ? juce::Colour(0xff743a48) : juce::Colour(0xff356b55));
                g.fillRoundedRectangle(action, 3.0f);
                g.setColour(textColour.withAlpha(available ? 0.98f : 0.68f));
                g.drawRoundedRectangle(action, 3.0f, 0.8f);
                g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
                g.drawFittedText(actionText, action.toNearestInt().reduced(3, 1),
                    juce::Justification::centred, 1);

                details.removeFromRight(5.0f);
                g.setColour(textColour);
                g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
                g.drawText(category, details.removeFromTop(14.0f).toNearestInt(),
                    juce::Justification::centredLeft, false);
                g.setColour(textColour);
                g.setFont(juce::Font(juce::FontOptions(13.5f).withStyle("Bold")));
                g.drawFittedText(name, details.removeFromTop(20.0f).toNearestInt(),
                    juce::Justification::centredLeft, 1);
                g.setColour(mutedColour);
                g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
                g.drawFittedText(description, details.toNearestInt(),
                    juce::Justification::centredLeft, 2);
                g.setColour(available ? textColour : screenAccent.withBrightness(0.92f));
                g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
                auto statusArea = details.toNearestInt();
                statusArea = statusArea.removeFromBottom(14);
                g.drawFittedText(!available ? "PLANNED / DSP NOT AVAILABLE"
                    : inserted ? "INSTALLED IN SIGNAL CHAIN" : "READY TO ADD",
                    statusArea, juce::Justification::centredLeft, 1);
            }
        }
        else
        {
            const auto heading = item != nullptr ? item->label.toUpperCase() : "NO LIBRARY ITEMS";
            g.setColour(screenAccent.withAlpha(0.20f));
            auto categoryCard = content.reduced(8.0f, 3.0f);
            g.fillRoundedRectangle(categoryCard, 4.0f);
            g.setColour(screenAccent.withAlpha(0.9f));
            g.drawRoundedRectangle(categoryCard, 4.0f, 1.0f);
            g.setColour(textColour);
            g.setFont(juce::Font(juce::FontOptions(14.5f).withStyle("Bold")));
            g.drawFittedText("CATEGORY  /  " + heading, categoryCard.toNearestInt().reduced(8, 2),
                juce::Justification::centred, 1);
            g.setColour(mutedColour);
            g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
            auto hintArea = categoryCard.toNearestInt().reduced(8);
            hintArea = hintArea.removeFromBottom(14);
            g.drawFittedText("TURN ALL CATEGORIES TO BROWSE PEDALS IN THIS SECTION",
                hintArea, juce::Justification::centred, 1);
        }
    }
    else if (displayPage == 2)
    {
        const auto pageEffectOrder = processorRef.getEffectOrder();
        std::array<int, 10> activeEffects {};
        int count = 0;
        int selectedPosition = -1;
        for (const int effect : pageEffectOrder)
            if (processorRef.isEffectInChain(effect) && count < static_cast<int>(activeEffects.size()))
            {
                if (effect == selectedEffect) selectedPosition = count;
                activeEffects[static_cast<std::size_t>(count++)] = effect;
            }

        g.setFont(smallBold);
        g.setColour(mutedColour);
        g.drawText(count == 0 ? "NO EFFECTS INSTALLED" :
            "SIGNAL ORDER  /  " + juce::String(count) + " ACTIVE MODULES",
            content.removeFromTop(14.0f).toNearestInt(), juce::Justification::centredLeft, false);
        if (count > 0)
        {
            const float gap = 3.0f;
            const float nodeWidth = (content.getWidth() - gap * static_cast<float>(count - 1))
                / static_cast<float>(count);
            for (int i = 0; i < count; ++i)
            {
                auto node = juce::Rectangle<float>(content.getX()
                    + static_cast<float>(i) * (nodeWidth + gap), content.getY() + 12.0f,
                    nodeWidth, juce::jmax(12.0f, content.getHeight() - 12.0f));
                const bool selected = i == selectedPosition;
                const int effect = activeEffects[static_cast<std::size_t>(i)];
                g.setColour(selected ? accent.withAlpha(0.36f)
                                     : juce::Colours::white.withAlpha(0.07f));
                g.fillRoundedRectangle(node, 2.5f);
                g.setColour(selected ? accent : mutedColour.withAlpha(0.7f));
                g.drawRoundedRectangle(node, 2.5f, selected ? 1.2f : 0.6f);
                g.setColour(textColour);
                g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
                g.drawFittedText(effectName(effect).toUpperCase(),
                    node.toNearestInt().reduced(2, 1), juce::Justification::centred, 1);
            }
        }
    }
    else if (displayPage == 3)
    {
        static constexpr std::array<const char*, 13> moduleNames {
            "OD", "FUZZ", "AT-03", "CLIP", "PHASER", "RING", "FLANGE",
            "TREM*", "VIBE", "DELAY", "CAB", "EQ", "COMP"
        };
        const float gap = 3.0f;
        const float cellWidth = (content.getWidth() - gap * 6.0f) / 7.0f;
        const float cellHeight = (content.getHeight() - gap) * 0.5f;
        for (int i = 0; i < 13; ++i)
        {
            const int column = i % 7;
            const int row = i / 7;
            auto cell = juce::Rectangle<float>(
                content.getX() + static_cast<float>(column) * (cellWidth + gap),
                content.getY() + static_cast<float>(row) * (cellHeight + gap),
                cellWidth, cellHeight);
            const bool installed = processorRef.isEffectInChain(i);
            const auto cellColour = installed ? accent : mutedColour;
            g.setColour(installed ? accent.withAlpha(0.19f)
                                  : juce::Colours::white.withAlpha(0.045f));
            g.fillRoundedRectangle(cell, 2.0f);
            g.setColour(cellColour.withAlpha(installed ? 0.95f : 0.38f));
            g.drawRoundedRectangle(cell, 2.0f, 0.7f);
            g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
            g.drawFittedText(moduleNames[static_cast<std::size_t>(i)], cell.toNearestInt(),
                             juce::Justification::centred, 1);
        }
    }
    else if (displayPage == 4)
    {
        const auto toDb = [](float peak)
        {
            return peak > 1.0e-6f ? 20.0f * std::log10(peak) : -120.0f;
        };
        const float labelWidth = 18.0f;
        const float valueWidth = 48.0f;
        const float barHeight = juce::jmax(7.0f, (content.getHeight() - 4.0f) * 0.42f);
        for (int channel = 0; channel < 2; ++channel)
        {
            const float y = content.getY() + static_cast<float>(channel) * (barHeight + 4.0f);
            const float peak = channel == 0 ? displayPeakLeft : displayPeakRight;
            const float level = juce::jlimit(0.0f, 1.0f, peak);
            g.setColour(textColour);
            g.setFont(smallBold);
            g.drawText(channel == 0 ? "L" : "R",
                juce::Rectangle<float>(content.getX(), y, labelWidth, barHeight).toNearestInt(),
                juce::Justification::centredLeft, false);
            auto bar = juce::Rectangle<float>(content.getX() + labelWidth + 4.0f, y,
                juce::jmax(20.0f, content.getWidth() - labelWidth - valueWidth - 12.0f),
                barHeight);
            g.setColour(juce::Colours::white.withAlpha(0.10f));
            g.fillRoundedRectangle(bar, 2.0f);
            auto fill = bar.withWidth(bar.getWidth() * level);
            g.setColour(level > 0.92f ? juce::Colour(0xffff655e) : accent);
            if (!fill.isEmpty()) g.fillRoundedRectangle(fill, 2.0f);
            g.setColour(textColour);
            g.setFont(smallBold);
            g.drawText(juce::String(toDb(peak), 1) + " dB",
                juce::Rectangle<float>(bar.getRight() + 5.0f, y, valueWidth, barHeight).toNearestInt(),
                juce::Justification::centredRight, false);
        }
    }
    else
    {
        const float gap = 1.5f;
        const float barWidth = (content.getWidth() - gap * 31.0f) / 32.0f;
        for (int line = 1; line <= 2; ++line)
        {
            const float y = content.getY() + content.getHeight()
                * static_cast<float>(line) / 3.0f;
            g.setColour(juce::Colours::white.withAlpha(0.09f));
            g.drawLine(content.getX(), y, content.getRight(), y, 0.55f);
        }
        for (std::size_t i = 0; i < spectrumBands.size(); ++i)
        {
            const float level = juce::jlimit(0.0f, 1.0f, spectrumBands[i]);
            const float height = juce::jmax(1.0f, content.getHeight() * level);
            auto bar = juce::Rectangle<float>(
                content.getX() + static_cast<float>(i) * (barWidth + gap),
                content.getBottom() - height, barWidth, height);
            g.setColour(screenAccent.withAlpha(0.28f + 0.72f * level));
            g.fillRoundedRectangle(bar, 1.0f);
        }
        g.setColour(mutedColour);
        g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
        g.drawText("35 Hz", juce::Rectangle<float>(content.getX(), content.getBottom() - 12.0f,
            35.0f, 12.0f).toNearestInt(), juce::Justification::centredLeft, false);
        g.drawText("18 kHz", juce::Rectangle<float>(content.getRight() - 42.0f,
            content.getBottom() - 12.0f, 42.0f, 12.0f).toNearestInt(),
            juce::Justification::centredRight, false);
    }

    const float markerY = screen.getBottom() - 3.0f;
    const float markerWidth = 3.0f;
    for (int page = 0; page < 6; ++page)
    {
        const float x = screen.getCentreX() + (static_cast<float>(page) - 2.5f) * 7.0f;
        g.setColour(page == displayPage ? accent.withAlpha(0.98f)
                                        : juce::Colours::white.withAlpha(0.25f));
        g.fillRoundedRectangle(x - markerWidth * 0.5f, markerY, markerWidth, 1.6f, 0.8f);
    }

    g.setColour(juce::Colours::white.withAlpha(0.025f));
    for (float y = b.getY() + 4; y < b.getBottom(); y += 5)
        g.drawLine(b.getX() + 4, y, b.getRight() - 4, y, 0.5f);
}

void GBDVPedalboardComponent::mouseDown(const juce::MouseEvent& event)
{
    if (displayPage != 1 || !oledBounds.contains(event.getPosition())
        || !libraryActionBounds.contains(event.position))
        return;

    const int effect = getLibraryNavigationEffectIndex();
    if (effect < 0)
        return;

    if (processorRef.isEffectInChain(effect))
    {
        processorRef.setEffectInChain(effect, false);
        if (selectedEffect == effect)
        {
            const auto order = processorRef.getEffectOrder();
            const auto next = std::find_if(order.begin(), order.end(),
                [this](int candidate) { return processorRef.isEffectInChain(candidate); });
            if (next != order.end())
                selectEffect(*next);
            else
            {
                selectedEffect = 0;
                updateDisplayText();
                refreshTiles();
            }
        }
        else
            refreshTiles();
    }
    else
        addSelectedLibraryEffect();

    updateLibraryStatus();
    repaint();
}

void GBDVPedalboardComponent::mouseWheelMove(
    const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (displayPage != 1 || !oledBounds.contains(event.getPosition())
        || std::abs(wheel.deltaY) < 0.001f)
        return;

    const int direction = wheel.deltaY > 0.0f ? -1 : 1;
    selectLibraryNavigationPosition(selectedLibraryNavigationPosition + direction);
    repaint();
}

void GBDVPedalboardComponent::resized()
{
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 820.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto bounds = getLocalBounds().reduced(px(8), px(6));
    auto header = bounds.removeFromTop(px(25));
    sectionTitle.setBounds(header.removeFromLeft(px(148)));
    displayPreviousButton.setBounds({});
    displayNextButton.setBounds({});
    displayLabel.setBounds(header.reduced(px(2), 0));

    // The OLED is the single workspace surface. Every page occupies this same
    // inset rectangle; the physical pedal tiles are children of the Pedalboard
    // page only and are hidden on Library, Chain, Engine, VU and Spectrum.
    oledBounds = getLocalBounds().reduced(px(3), px(2));

    auto content = bounds.reduced(px(5), px(3));
    libraryStatus.setBounds({});
    libraryStatus.setVisible(false);

    cabinetBounds = {};
    const auto order = processorRef.getEffectOrder();
    int activeCount = 0;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect))
            ++activeCount;

    if (displayPage == 0 && activeCount > 0)
    {
        constexpr int columns = 4;
        const int rows = (activeCount + columns - 1) / columns;
        // Leave a real channel between pedals for the patch leads and jack plugs.
        const int gap = px(22);
        const int availableWidth = juce::jmax(1, content.getWidth());
        content.removeFromTop(px(16));
        const int availableHeight = juce::jmax(1, content.getHeight());
        const int tileSize = juce::jmax(1, juce::jmin(px(220), juce::jmin(
            (availableWidth - gap * (columns - 1)) / columns,
            (availableHeight - gap * (rows - 1)) / juce::jmax(1, rows))));
        const int totalHeight = rows * tileSize + juce::jmax(0, rows - 1) * gap;
        const int originY = content.getCentreY() - totalHeight / 2;

        int position = 0;
        for (const int effect : order)
        {
            auto& tile = tiles[static_cast<std::size_t>(effect)];
            if (!processorRef.isEffectInChain(effect))
            {
                tile->setVisible(false);
                tile->setBounds({});
                continue;
            }

            const int row = position / columns;
            const int signalColumn = position % columns;
            const int itemsInRow = juce::jmin(columns, activeCount - row * columns);
            const int rowWidth = itemsInRow * tileSize + juce::jmax(0, itemsInRow - 1) * gap;
            const int rowOriginX = content.getCentreX() - rowWidth / 2;
            // Serpentine layout keeps physical neighbours adjacent in signal order.
            const int visualColumn = (row & 1) != 0
                ? itemsInRow - 1 - signalColumn : signalColumn;
            tile->setBounds(rowOriginX + visualColumn * (tileSize + gap),
                            originY + row * (tileSize + gap),
                            tileSize, tileSize);
            tile->setVisible(true);
            ++position;
        }
    }
    else
    {
        for (auto& tile : tiles)
        {
            if (tile)
            {
                tile->setVisible(false);
                tile->setBounds({});
            }
        }
    }

    librarySearch.setBounds({});
    categorySelector.setBounds({});
    librarySelector.setBounds({});
    addButton.setBounds({});
    removeButton.setBounds({});
    moveEarlierButton.setBounds({});
    moveLaterButton.setBounds({});
    colourLabel.setBounds({});
    colourSelector.setBounds({});
    for (auto& footswitch : footswitches)
        footswitch.setBounds({});

    if (patchCableOverlay != nullptr)
    {
        patchCableOverlay->setBounds(getLocalBounds());
        patchCableOverlay->toFront(false);
        patchCableOverlay->repaint();
    }
}
