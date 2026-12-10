#include "PedalboardComponent.h"
#include "FX/EffectRegistry.h"
#include <BinaryData.h>
#include <algorithm>
#include <cmath>

namespace
{
struct FactoryArtworkDescriptor { const char* fileName; const char* displayName; };

const std::array<FactoryArtworkDescriptor, 40>& getFactoryArtworkDescriptors()
{
    static constexpr std::array<FactoryArtworkDescriptor, 40> artwork {{
        { "08a820fc79158054746f1126e5e61c6c.jpg", "WITCH HOUSE / UNDERGROUND" },
        { "0cd44c88aec7a54237a2d8db14fb6207.jpg", "CRYSTAL CASTLES / X-RAY" },
        { "0ff4ae6b71b4974c4d99f2e39942544b.jpg", "POP-PUNK / EMO LOGOS" },
        { "10f63a9b42612201c588e736003883ed.jpg", "EMO SKETCH / ALT" },
        { "1364b4049517aa1f927f74786593a616.jpg", "INDUSTRIAL / CYBER" },
        { "19bbee7d8524a2f9ff71b7febfc66006.jpg", "GOTHIC METAL / LOGOS" },
        { "200b5993857bfd700872acc40171624f.jpg", "DARK SYNTH / SKULL" },
        { "2c5ec09337235e3ab07aac7e4514f2eb.jpg", "GOTH / POST-PUNK ARCHIVE" },
        { "312aef71d722d085349ae6d37c02ea75.jpg", "MARILYN MANSON / PORTRAITS" },
        { "3cca208286e6af663a973c5d8b116a94.jpg", "WITCH HOUSE / GLITCH" },
        { "3d1510c86574ab238bee223436e38a62.jpg", "MARILYN MANSON / HOLY WOOD" },
        { "3d39d80a46d36fbab066dd5b5d895fb2.jpg", "PUNK / INDUSTRIAL STREET" },
        { "3ed39890c50493ef41660ea8fe2ccb76.jpg", "INDUSTRIAL / GAS MASK" },
        { "52700343d80f64f92e3bb0ef14732a1e.jpg", "GOTHIC TV / RITUAL" },
        { "532e9df350e4a048b3463551e3d78dc7.jpg", "VIOLET / MEDICAL DREAMCORE" },
        { "6a4c495661d6041d3e8719b7bf965802.jpg", "ALT ROCK / POP-PUNK LOGOS" },
        { "6b30cef178658f831a8550603206e75a.jpg", "PASTEL GOTH / WITCH HOUSE" },
        { "73715aab40b5db6910a26f16e44cafba.jpg", "EVANESCENCE / BLUE" },
        { "7de2432e60623f6c4e9795a869259723.jpg", "EVANESCENCE / STARS" },
        { "7eb837b4cc3b5626521c3b763cde8abd.jpg", "EVANESCENCE / GOTHIC" },
        { "80dc44bd930febe4474161fd0af6a909.jpg", "EVANESCENCE / DARK BLUE" },
        { "8a4addf89d6629d22bd6314284c5cac7.jpg", "BIOMECH / INDUSTRIAL" },
        { "9dbdf7d6aa56b8dc987b7cfe1d38af16.jpg", "MARILYN MANSON / GREEN" },
        { "9e90b5d8f8799d8166bdff8215ed9763.jpg", "INDUSTRIAL / HARDWARE" },
        { "a4de25b2c11b26762a793951f81c4f1d.jpg", "INDUSTRIAL / BAND LOGOS" },
        { "a9d01a78be0bd1cfd0e8a00ec7840186.jpg", "DARK ROMANTIC / CLASSICAL" },
        { "aade6bb2ec10a595994a0802953ae21c.jpg", "DARK GOTHIC PORTRAIT" },
        { "ad4c82f134465ddefcbc4c2ab2ca963a.jpg", "DARKWAVE / POST-PUNK LOGOS" },
        { "b25c4fd0bce33a827183f94f94976cdd.jpg", "GOTH / BUTTERFLY" },
        { "b27012f6cc56394d7fa2bbb8dffd21ec.jpg", "WITCH HOUSE / DREAMCORE" },
        { "b322396ddf7094ee0c5ad4127c3372f2.jpg", "DREAMCORE / LIMINAL" },
        { "c2626abc280936aa6072a743353bd6e6.jpg", "CRYSTAL CASTLES / ARCHIVE" },
        { "d142abab1082b92b23bc9b6b075efb2f.jpg", "EVANESCENCE / GOTHIC ARCHIVE" },
        { "d4da317814bb24824b22df08e6b2bf14.jpg", "ROCK / GRUNGE" },
        { "d6520215b83965483a2cd3820f88a123.jpg", "CRYSTAL CASTLES / BLUE" },
        { "d66b08121c1f6343931c29767e09b0a9.jpg", "DARK GOTHIC / MOON" },
        { "d7e88b6050414d117a1168a0d4af97dc.jpg", "SISTERS OF MERCY / GOTHIC" },
        { "dbc9be59f2308b64f6eedfeb7a88d7d2.jpg", "GOTHIC SKELETON / ETCHING" },
        { "e8ca7c6f51eb137988299f663bf36b1a.jpg", "POST-HARDCORE / EMO" },
        { "f8e777ed2de4a28e9487e64bd67a3768.jpg", "GOTHIC / OCCULT GREEN" }
    }};
    return artwork;
}

juce::String getFactoryArtworkName(int index)
{
    return getFactoryArtworkDescriptors()[static_cast<std::size_t>(
        juce::jlimit(0, 39, index))].displayName;
}

juce::Image getFactoryArtworkPreview(int index)
{
    struct CacheEntry { int index = -1; juce::Image image; };
    static std::array<CacheEntry, 8> cache {};
    static std::size_t replacementIndex = 0;
    const int safeIndex = juce::jlimit(0, 39, index);
    for (const auto& entry : cache)
        if (entry.index == safeIndex && entry.image.isValid())
            return entry.image;

    const auto& descriptor = getFactoryArtworkDescriptors()[static_cast<std::size_t>(safeIndex)];
    const char* imageData = nullptr;
    int imageDataSize = 0;
    for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
    {
        const auto* original = BinaryData::originalFilenames[resource];
        if (original != nullptr
            && juce::File(original).getFileName().equalsIgnoreCase(descriptor.fileName))
        {
            imageData = BinaryData::getNamedResource(BinaryData::namedResourceList[resource],
                                                     imageDataSize);
            break;
        }
    }
    if (imageData == nullptr || imageDataSize <= 0)
        return {};

    auto image = juce::ImageFileFormat::loadFrom(
        imageData, static_cast<std::size_t>(imageDataSize));
    if (!image.isValid())
        return {};

    constexpr int maxPreviewDimension = 240;
    const int largestDimension = juce::jmax(image.getWidth(), image.getHeight());
    if (largestDimension > maxPreviewDimension)
    {
        const float scale = static_cast<float>(maxPreviewDimension)
            / static_cast<float>(largestDimension);
        image = image.rescaled(
            juce::jmax(1, juce::roundToInt(image.getWidth() * scale)),
            juce::jmax(1, juce::roundToInt(image.getHeight() * scale)),
            juce::Graphics::highResamplingQuality);
    }
    cache[replacementIndex] = { safeIndex, image };
    replacementIndex = (replacementIndex + 1) % cache.size();
    return image;
}

juce::String effectName(int index)
{
    static const juce::StringArray names {
        "OVERDRIVE", "FUZZ", "CHORUS", "HARD CLIP", "PHASER",
        "RING MOD", "FLANGER", "TREMOLO", "VIBRATO", "DELAY", "AMP / CAB", "PARAMETRIC EQ", "COMPRESSOR"
    };
    return names[juce::jlimit(0, names.size() - 1, index)];
}
juce::StringArray parameterIds(int index)
{
    static const juce::StringArray modPrefixes {
        "phaser", "ring", "flanger", "tremolo", "vibrato", "delay"
    };
    if (index == 0) return { "drive", "tone", "level", "mix" };
    if (index == 1) return { "fuzzDrive", "fuzzTone", "fuzzLevel", "fuzzMix" };
    if (index == 2) return { "chorusRate", "chorusDepth", "chorusMix", "chorusFeedback", "chorusTone", "chorusWidth" };
    if (index == 3) return { "clipInputGain", "clipThreshold", "clipLevel", "clipMix" };
    if (index == 10) return { "cabDrive", "cabLowCut", "cabHighCut", "cabPresence",
                                  "cabMicBlend", "cabMicPosition", "cabLevel", "cabMix" };
    if (index == 11) return { "eqLow", "eqMidGain", "eqMidFrequency", "eqMidQ",
                              "eqHigh", "eqOutput", "eqMix" };
    if (index == 12) return { "compThreshold", "compRatio", "compAttack", "compRelease",
                              "compKnee", "compMakeup", "compMix" };
    if (index >= 4 && index <= 9)
    {
        const auto prefix = modPrefixes[index - 4];
        return { prefix + "Rate", prefix + "Depth", prefix + "Mix",
                 prefix + "Feedback", prefix + "Tone", prefix + "Width" };
    }
    return {};
}
juce::StringArray parameterNames(int index)
{
    if (index == 0 || index == 1) return { "DRIVE", "TONE", "LEVEL", "MIX" };
    if (index == 2) return { "RATE", "DEPTH", "MIX", "FEEDBACK", "TONE", "WIDTH" };
    if (index == 3) return { "INPUT", "THRESH", "LEVEL", "MIX" };
    if (index == 10) return { "DRIVE", "LOW CUT", "HIGH CUT", "PRESENCE",
                                "MIC BLEND", "MIC POSITION", "LEVEL", "MIX" };
    if (index == 11) return { "LOW", "MID", "FREQ", "Q", "HIGH", "OUTPUT", "MIX" };
    if (index == 12) return { "THRESH", "RATIO", "ATTACK", "RELEASE", "KNEE", "MAKEUP", "MIX" };
    if (index == 5) return { "CARRIER", "DEPTH", "MIX", "FEEDBACK", "TONE", "WIDTH" };
    if (index == 9) return { "TIME", "DEPTH", "MIX", "FEEDBACK", "TONE", "WIDTH" };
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
        g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
        g.drawFittedText(mark, sticker.toNearestInt().reduced(1), juce::Justification::centred, 1);
    }

    // The Pedalboard view uses compact, raised pedal controls; the Rack view
    // uses rack rails and patch sockets in the exact same tile footprint.
    if (!owner.modularRack)
    {
        for (int i = 0; i < 2; ++i)
        {
            const float diameter = 13.0f;
            const float knobX = b.getX() + 13.0f + static_cast<float>(i) * 21.0f;
            const float knobY = b.getY() + 13.0f;
            g.setColour(juce::Colours::black.withAlpha(0.68f));
            g.fillEllipse(knobX - 1.0f, knobY + 2.0f, diameter + 2.0f, diameter + 2.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9a9da7),
                knobX, knobY, juce::Colour(0xff171922), knobX + diameter, knobY + diameter, false));
            g.fillEllipse(knobX, knobY, diameter, diameter);
            g.setColour(juce::Colours::white.withAlpha(0.52f));
            g.drawEllipse(knobX + 0.7f, knobY + 0.7f, diameter - 1.4f, diameter - 1.4f, 0.7f);
            const float markAngle = -1.05f + 0.62f * static_cast<float>((effectIndex + i * 2) % 5);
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

    g.setColour(juce::Colours::white.withAlpha(0.25f));
    g.drawLine(b.getX()+radius, b.getY()+1.0f, b.getRight()-radius, b.getY()+1.0f, 1.2f);
    g.setColour(selected ? juce::Colour(0xffffd8a2) : juce::Colours::white.withAlpha(0.24f));
    g.drawRoundedRectangle(b.reduced(1), radius, selected ? 2.3f : 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.30f));
    g.drawRoundedRectangle(b.reduced(3), juce::jmax(2.0f, radius-2.0f), 0.8f);
    g.setColour(juce::Colours::white.withAlpha(active ? 0.98f : 0.42f));
    g.setFont(juce::Font(juce::FontOptions(owner.modularRack ? 11.5f : 13.0f).withStyle("Bold")));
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
    g.setColour(juce::Colours::white.withAlpha(0.72f));
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    const auto stateText = active ? (selected ? "SELECTED  /  ACTIVE" : "IN SIGNAL CHAIN")
        : inserted ? (selected ? "SELECTED  /  BYPASSED" : "BYPASSED")
                   : "AVAILABLE MODULE";
    g.drawText(stateText, getLocalBounds().reduced(5, 2).removeFromBottom(15),
               juce::Justification::centred, false);
}

void GBDVPedalboardComponent::PedalTile::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown())
        owner.selectEffect(effectIndex);
}

GBDVPedalboardComponent::GBDVPedalboardComponent(UniversalFXEngineAudioProcessor& p)
    : processorRef(p)
{
    const int initialSkin = processorRef.getUiSkinId();
    librarySkinPosition = initialSkin >= 29 && initialSkin <= 68 ? initialSkin - 29 : 0;
    sectionTitle.setText("SIGNAL CHAIN", juce::dontSendNotification);
    sectionTitle.setColour(juce::Label::textColourId, juce::Colour(0xfff4e9e9));
    sectionTitle.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(sectionTitle);

    displayLabel.setJustificationType(juce::Justification::centred);
    displayLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffbd72));
    displayLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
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

    categorySelector.addItem("ALL CATEGORIES", 1);
    categorySelector.addItem("DRIVE", 2);
    categorySelector.addItem("AMP / CAB", 3);
    categorySelector.addItem("MODULATION", 4);
    categorySelector.addItem("TIME / SPACE", 5);
    categorySelector.addItem("DYNAMICS", 6);
    categorySelector.addItem("STEREO", 7);
    categorySelector.addItem("VOCAL", 8);
    categorySelector.addItem("RESTORATION", 9);
    categorySelector.addItem("TONE / MASTERING", 10);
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
    colourLabel.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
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
    const int parameterIndex = page * 6 + index;
    return index < 0 || index >= 6 || page < 0 || parameterIndex >= ids.size()
        ? juce::String() : ids[parameterIndex];
}

juce::String GBDVPedalboardComponent::getSelectedParameterName(int index, int page) const
{
    if (!processorRef.isEffectInChain(selectedEffect))
        return "--";
    const auto names = parameterNames(selectedEffect);
    const int parameterIndex = page * 6 + index;
    return index >= 0 && index < 6 && page >= 0 && parameterIndex < names.size()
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
    return item.isCategory ? -1 : effectIndexForCatalogueId(item.catalogueId);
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
    const int safeCategory = juce::jlimit(1, 10, categoryId);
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
    if (effect < 0) return;

    processorRef.setEffectInChain(effect, true);
    selectEffect(effect);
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

    auto order = processorRef.getEffectOrder();
    std::array<int, 10> activeSlots {};
    int activeCount = 0;
    int selectedPosition = -1;

    for (int slot = 0; slot < static_cast<int>(order.size()); ++slot)
    {
        const int effect = order[static_cast<std::size_t>(slot)];
        if (!processorRef.isEffectInChain(effect))
            continue;

        if (effect == selectedEffect)
            selectedPosition = activeCount;
        activeSlots[static_cast<std::size_t>(activeCount++)] = slot;
    }

    if (selectedPosition < 0 || activeCount < 2)
        return;

    const int targetPosition = selectedPosition + (direction < 0 ? -1 : 1);
    if (targetPosition < 0 || targetPosition >= activeCount)
        return;

    std::swap(order[static_cast<std::size_t>(activeSlots[static_cast<std::size_t>(selectedPosition)])],
              order[static_cast<std::size_t>(activeSlots[static_cast<std::size_t>(targetPosition)])]);
    processorRef.setEffectOrder(order);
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
    sectionTitle.setText(modularRack ? "MODULAR RACK  /  PATCH BAY"
                                     : "PEDALBOARD  /  SIGNAL FLOW",
                         juce::dontSendNotification);
    updateDisplayText();
    repaint();
    for (auto& tile : tiles) if (tile) tile->repaint();
    refreshTiles();
}

void GBDVPedalboardComponent::setDisplayPage(int direction)
{
    displayPage = (displayPage + (direction < 0 ? 4 : 1)) % 5;
    updateDisplayText();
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
    if (displayPage == 3)
        updateDisplayText();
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

    if (displayPage == 4)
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
            pageText = "SKIN LIBRARY  /  40 FACTORY ARTWORKS";
            break;
        case 1:
            pageText = "CHAIN SELECT  /  " + effectName(selectedEffect).toUpperCase();
            break;
        case 2:
            pageText = "ENGINE STATUS  /  13 DSP MODULES";
            break;
        case 3:
            pageText = "VU METER  /  POST-CHAIN L + R";
            break;
        default:
            pageText = "SPECTRUM  /  REAL-TIME FFT";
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
            bool hasMatches = false;
            for (std::size_t i = 0; i < matchCount; ++i)
                if (matches[i] != nullptr && matches[i]->category == entry.category)
                { hasMatches = true; break; }
            if (hasMatches)
                libraryNavigation.push_back({ true, 0, juce::String(entry.category.data()) });
            continue;
        }

        if (entry.effect == nullptr) continue;
        const auto matchEnd = matches.begin() + static_cast<std::ptrdiff_t>(matchCount);
        if (std::find(matches.begin(), matchEnd, entry.effect) == matchEnd) continue;

        const int catalogueId = static_cast<int>(entry.effect - catalogue.data()) + 1;
        const auto status = ufx::isEffectAvailable(*entry.effect) ? "  •  READY"
            : (entry.effect->status == ufx::EffectStatus::inDevelopment ? "  •  IN DEV" : "  •  PLANNED");
        libraryNavigation.push_back({ false, catalogueId,
            juce::String(entry.effect->name.data()) + status });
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
        libraryStatus.setText("NO MATCHES  /  TRY ANOTHER SEARCH", juce::dontSendNotification);
        updateDisplayText();
        return;
    }

    const auto& item = libraryNavigation[static_cast<std::size_t>(selectedLibraryNavigationPosition)];
    const auto selectedName = item.label.toUpperCase();

    if (item.isCategory)
        libraryStatus.setText("CATEGORY  /  " + selectedName
            + "  /  TURN TO BROWSE DEVICES", juce::dontSendNotification);
    else if (getLibraryNavigationEffectIndex() >= 0)
        libraryStatus.setText("SELECTED  /  " + selectedName
            + "  /  READY TO ADD", juce::dontSendNotification);
    else
        libraryStatus.setText("COMING SOON  /  " + selectedName
            + "  /  DSP NOT AVAILABLE", juce::dontSendNotification);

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
        "OD", "FUZZ", "CHORUS", "CLIP", "PHASER",
        "RING", "FLANGE", "TREM", "VIBE", "DELAY", "CAB", "EQ", "COMP"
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
    const auto top = modularRack ? juce::Colour(0xff252333)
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
    g.setColour(accent.withAlpha(0.68f));
    g.drawRoundedRectangle(b, modularRack ? 7.0f : 13.0f, 1.3f);

    // Patch leads connect the physical pedal tiles to the amp/cab endpoint,
    // giving the screen a clear BIAS-style signal-chain reading.
    const auto order = processorRef.getEffectOrder();
    juce::Array<juce::Rectangle<float>> activePedals;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect))
            activePedals.add(tiles[static_cast<std::size_t>(effect)]->getBounds().toFloat());
    for (int i = 0; i + 1 < activePedals.size(); ++i)
    {
        const auto from = activePedals.getReference(i);
        const auto to = activePedals.getReference(i + 1);
        juce::Path cable;
        cable.startNewSubPath(from.getRight() - 1.0f, from.getCentreY());
        cable.cubicTo(from.getRight() + 10.0f, from.getCentreY() + 10.0f,
                      to.getX() - 10.0f, to.getCentreY() - 10.0f,
                      to.getX() + 1.0f, to.getCentreY());
        g.setColour(juce::Colours::black.withAlpha(0.92f));
        g.strokePath(cable, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
        g.setColour(accent.withAlpha(0.82f));
        g.strokePath(cable, juce::PathStrokeType(1.25f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }
    auto cab = cabinetBounds.toFloat();
    if (!activePedals.isEmpty() && !cab.isEmpty())
    {
        const auto last = activePedals.getLast();
        juce::Path outputCable;
        outputCable.startNewSubPath(last.getRight() - 1.0f, last.getCentreY());
        outputCable.cubicTo(last.getRight() + 12.0f, last.getCentreY() + 8.0f,
                            cab.getX() - 12.0f, cab.getCentreY(),
                            cab.getX() + 1.0f, cab.getCentreY());
        g.setColour(juce::Colours::black.withAlpha(0.92f));
        g.strokePath(outputCable, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        g.setColour(accent.withAlpha(0.82f));
        g.strokePath(outputCable, juce::PathStrokeType(1.25f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    }
    if (!cab.isEmpty())
    {
        g.setColour(juce::Colours::black.withAlpha(0.76f));
        g.fillRoundedRectangle(cab.translated(0.0f, 3.0f), 7.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff343b48),
            cab.getTopLeft(), juce::Colour(0xff090b12), cab.getBottomRight(), false));
        g.fillRoundedRectangle(cab, 7.0f);
        g.setColour(accent.withAlpha(0.70f));
        g.drawRoundedRectangle(cab, 7.0f, 1.1f);
        for (int speaker = 0; speaker < 2; ++speaker)
        {
            const float diameter = juce::jmin(22.0f, cab.getWidth() * 0.34f);
            const float x = cab.getCentreX() - diameter * 0.5f;
            const float y = cab.getY() + 9.0f + speaker * (diameter + 5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.86f));
            g.fillEllipse(x, y, diameter, diameter);
            g.setColour(accent.withAlpha(0.35f));
            g.drawEllipse(x + 2.0f, y + 2.0f, diameter - 4.0f, diameter - 4.0f, 1.0f);
            g.setColour(juce::Colours::white.withAlpha(0.16f));
            g.fillEllipse(x + diameter * 0.38f, y + diameter * 0.38f,
                          diameter * 0.24f, diameter * 0.24f);
        }
        g.setColour(juce::Colours::white.withAlpha(0.78f));
        g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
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
    g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.19f), screen.getTopLeft(),
        juce::Colour(0xff03050a), screen.getBottomRight(), false));
    g.fillRoundedRectangle(screen, 5.0f);
    g.setColour(accent.withAlpha(0.72f));
    g.drawRoundedRectangle(screen, 5.0f, 1.1f);

    auto content = screen.withTrimmedTop(
        juce::jmax(0.0f, static_cast<float>(displayLabel.getBottom()) - screen.getY() + 2.0f))
        .reduced(8.0f, 2.0f);
    content.setBottom(juce::jmin(content.getBottom(), screen.getBottom() - 7.0f));
    const auto textColour = juce::Colour(0xffe7e9f2);
    const auto mutedColour = juce::Colour(0xff8e95a8);
    const auto smallBold = juce::Font(juce::FontOptions(8.0f).withStyle("Bold"));
    const auto normalFont = juce::Font(juce::FontOptions(9.0f).withStyle("Bold"));

    if (displayPage == 0)
    {
        librarySkinHeroBounds = {};
        librarySkinThumbBounds.fill(juce::Rectangle<float> {});
        librarySkinThumbIndices.fill(-1);

        auto gallery = content.reduced(1.0f, 0.0f);
        const float heroWidth = juce::jlimit(92.0f, 154.0f, gallery.getWidth() * 0.24f);
        librarySkinHeroBounds = gallery.removeFromLeft(heroWidth).reduced(2.0f, 1.0f);
        auto hero = librarySkinHeroBounds;
        g.setColour(juce::Colours::black.withAlpha(0.42f));
        g.fillRoundedRectangle(hero.translated(0.0f, 1.5f), 3.0f);
        g.setColour(juce::Colour(0xff25141d));
        g.fillRoundedRectangle(hero, 3.0f);
        const auto selectedImage = getFactoryArtworkPreview(librarySkinPosition);
        if (selectedImage.isValid())
        {
            g.saveState();
            g.reduceClipRegion(hero.toNearestInt().reduced(1));
            g.drawImageWithin(selectedImage, hero.getX() + 1.0f, hero.getY() + 1.0f,
                              hero.getWidth() - 2.0f, hero.getHeight() - 2.0f,
                              juce::RectanglePlacement::centred);
            g.restoreState();
        }
        g.setColour(juce::Colours::black.withAlpha(0.78f));
        g.fillRect(hero.getX() + 1.0f, hero.getBottom() - 13.0f,
                   juce::jmax(0.0f, hero.getWidth() - 2.0f), 12.0f);
        g.setColour(juce::Colour(0xffffc0ad));
        g.setFont(juce::Font(juce::FontOptions(6.7f).withStyle("Bold")));
        g.drawFittedText("TAP TO APPLY", hero.toNearestInt().withTrimmedTop(
            juce::jmax(0, juce::roundToInt(hero.getHeight() - 13.0f))).reduced(2, 0),
            juce::Justification::centred, 1);
        g.setColour(accent.withAlpha(0.94f));
        g.drawRoundedRectangle(hero, 3.0f, 1.1f);

        gallery.removeFromLeft(5.0f);
        const float gap = 3.0f;
        const float thumbWidth = (gallery.getWidth() - gap * 4.0f) / 5.0f;
        for (int i = 0; i < 5; ++i)
        {
            const int offset = i < 2 ? i - 2 : i - 1;
            const int artworkIndex = (librarySkinPosition + offset + 40) % 40;
            auto tile = gallery.removeFromLeft(thumbWidth).reduced(1.0f, 1.0f);
            librarySkinThumbBounds[static_cast<std::size_t>(i)] = tile;
            librarySkinThumbIndices[static_cast<std::size_t>(i)] = artworkIndex;
            const auto thumbnail = getFactoryArtworkPreview(artworkIndex);
            g.setColour(juce::Colours::black.withAlpha(0.46f));
            g.fillRoundedRectangle(tile.translated(0.0f, 1.2f), 2.5f);
            g.setColour(juce::Colour(0xff19151d));
            g.fillRoundedRectangle(tile, 2.5f);
            if (thumbnail.isValid())
            {
                g.saveState();
                g.reduceClipRegion(tile.toNearestInt().reduced(1));
                g.drawImageWithin(thumbnail, tile.getX() + 1.0f, tile.getY() + 1.0f,
                                  tile.getWidth() - 2.0f, tile.getHeight() - 2.0f,
                                  juce::RectanglePlacement::centred);
                g.restoreState();
            }
            g.setColour(juce::Colours::black.withAlpha(0.70f));
            g.fillRect(tile.getX() + 1.0f, tile.getBottom() - 11.0f,
                       juce::jmax(0.0f, tile.getWidth() - 2.0f), 10.0f);
            g.setColour(textColour.withAlpha(0.96f));
            g.setFont(juce::Font(juce::FontOptions(6.2f).withStyle("Bold")));
            g.drawFittedText(getFactoryArtworkName(artworkIndex),
                tile.toNearestInt().withTrimmedTop(
                    juce::jmax(0, juce::roundToInt(tile.getHeight() - 11.0f))).reduced(2, 0),
                juce::Justification::centred, 1);
            g.setColour(artworkIndex == librarySkinPosition
                ? accent : juce::Colours::white.withAlpha(0.22f));
            g.drawRoundedRectangle(tile, 2.5f, artworkIndex == librarySkinPosition ? 1.1f : 0.6f);
            gallery.removeFromLeft(gap);
        }

        g.setColour(mutedColour);
        g.setFont(juce::Font(juce::FontOptions(6.4f)));
        g.drawText("40 ARTWORKS  /  SCROLL TO BROWSE  /  SELECT A PHOTO, TAP PREVIEW TO APPLY",
            content.toNearestInt(), juce::Justification::centredRight, false);
    }
    else if (displayPage == 1)
    {
        const auto order = processorRef.getEffectOrder();
        std::array<int, 10> activeEffects {};
        int count = 0;
        int selectedPosition = -1;
        for (const int effect : order)
            if (processorRef.isEffectInChain(effect) && count < static_cast<int>(activeEffects.size()))
            {
                if (effect == selectedEffect) selectedPosition = count;
                activeEffects[static_cast<std::size_t>(count++)] = effect;
            }

        g.setFont(smallBold);
        g.setColour(mutedColour);
        g.drawText(count == 0 ? "NO EFFECTS INSTALLED" :
            "SIGNAL ORDER  /  " + juce::String(count) + " ACTIVE MODULES",
            content.removeFromTop(10.0f).toNearestInt(), juce::Justification::centredLeft, false);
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
                g.setFont(juce::Font(juce::FontOptions(7.2f).withStyle("Bold")));
                g.drawFittedText(effectName(effect).toUpperCase(),
                    node.toNearestInt().reduced(2, 1), juce::Justification::centred, 1);
            }
        }
    }
    else if (displayPage == 2)
    {
        static constexpr std::array<const char*, 13> moduleNames {
            "OD", "FUZZ", "CHORUS", "CLIP", "PHASER", "RING", "FLANGE",
            "TREM", "VIBE", "DELAY", "CAB", "EQ", "COMP"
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
            g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));
            g.drawFittedText(moduleNames[static_cast<std::size_t>(i)], cell.toNearestInt(),
                             juce::Justification::centred, 1);
        }
    }
    else if (displayPage == 3)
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
            g.setColour(accent.withAlpha(0.28f + 0.72f * level));
            g.fillRoundedRectangle(bar, 1.0f);
        }
        g.setColour(mutedColour);
        g.setFont(juce::Font(juce::FontOptions(6.5f)));
        g.drawText("35 Hz", juce::Rectangle<float>(content.getX(), content.getBottom() - 7.0f,
            35.0f, 7.0f).toNearestInt(), juce::Justification::centredLeft, false);
        g.drawText("18 kHz", juce::Rectangle<float>(content.getRight() - 42.0f,
            content.getBottom() - 7.0f, 42.0f, 7.0f).toNearestInt(),
            juce::Justification::centredRight, false);
    }

    const float markerY = screen.getBottom() - 3.0f;
    const float markerWidth = 3.0f;
    for (int page = 0; page < 5; ++page)
    {
        const float x = screen.getCentreX() + (static_cast<float>(page) - 2.0f) * 7.0f;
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
    if (displayPage != 0 || !oledBounds.contains(event.getPosition()))
        return;

    const auto point = event.position;
    for (std::size_t i = 0; i < librarySkinThumbBounds.size(); ++i)
    {
        if (librarySkinThumbBounds[i].contains(point)
            && librarySkinThumbIndices[i] >= 0)
        {
            librarySkinPosition = librarySkinThumbIndices[i];
            updateDisplayText();
            repaint();
            return;
        }
    }

    if (librarySkinHeroBounds.contains(point))
    {
        const int skinId = 29 + juce::jlimit(0, 39, librarySkinPosition);
        if (onApplyLibrarySkin)
            onApplyLibrarySkin(skinId);
        repaint();
    }
}

void GBDVPedalboardComponent::mouseWheelMove(
    const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (displayPage != 0 || !oledBounds.contains(event.getPosition())
        || std::abs(wheel.deltaY) < 0.001f)
        return;

    const int direction = wheel.deltaY > 0.0f ? -1 : 1;
    librarySkinPosition = (librarySkinPosition + direction + 40) % 40;
    updateDisplayText();
    repaint();
}

void GBDVPedalboardComponent::resized()
{
    const float uiScale = juce::jlimit(0.5f, 1.0f, static_cast<float>(getWidth()) / 820.0f);
    const auto px = [uiScale](float value) { return juce::roundToInt(value * uiScale); };
    auto area = getLocalBounds().reduced(px(14), px(10));
    auto top = area.removeFromTop(px(25));
    sectionTitle.setBounds(top.removeFromLeft(px(148)));
    displayPreviousButton.setBounds(top.removeFromLeft(px(24)).reduced(px(1), px(2)));
    displayNextButton.setBounds(top.removeFromRight(px(24)).reduced(px(1), px(2)));
    displayLabel.setBounds(top.reduced(px(2), 0));
    oledBounds = displayLabel.getBounds().withHeight(displayLabel.getHeight() + px(72))
        .expanded(px(3), px(2));
    area.removeFromTop(px(74));
    area.removeFromTop(px(5));
    auto row = area.removeFromTop(juce::jmin(px(70), area.getHeight() / 2));
    const auto order = processorRef.getEffectOrder();
    int activeCount = 0;
    for (const int effect : order)
        if (processorRef.isEffectInChain(effect)) ++activeCount;
    cabinetBounds = row.removeFromRight(px(78)).reduced(px(3), px(2));
    const int gap = px(10);
    const int width = activeCount > 0 ? (row.getWidth() - gap * (activeCount - 1)) / activeCount : 0;
    int visibleSlot = 0;
    for (const int effect : order)
    {
        auto& tile = tiles[static_cast<std::size_t>(effect)];
        if (processorRef.isEffectInChain(effect))
        {
            tile->setVisible(true);
            tile->setBounds(row.removeFromLeft(width).reduced(px(2), px(1)));
            ++visibleSlot;
            if (visibleSlot < activeCount) row.removeFromLeft(gap);
        }
        else
        {
            tile->setVisible(false);
            tile->setBounds({});
        }
    }
    area.removeFromTop(px(7));
    auto searchRow = area.removeFromTop(px(24));
    librarySearch.setBounds(searchRow.removeFromLeft(juce::jmin(px(300), searchRow.getWidth() / 2)).reduced(px(2)));
    libraryStatus.setBounds(searchRow.reduced(px(4), 0));
    categorySelector.setBounds({});
    librarySelector.setBounds({});
    addButton.setBounds({});
    removeButton.setBounds({});
    moveEarlierButton.setBounds({});
    moveLaterButton.setBounds({});
    colourLabel.setBounds({});
    colourSelector.setBounds({});
    area.removeFromTop(px(8));
    auto switchRow = area.removeFromTop(px(30));
    const int switchGap = px(4);
    const int switchWidth = (switchRow.getWidth() - switchGap * 9) / 10;
    for (int i = 0; i < static_cast<int>(footswitches.size()); ++i)
    {
        auto& footswitch = footswitches[static_cast<std::size_t>(i)];
        footswitch.setBounds(switchRow.removeFromLeft(switchWidth).reduced(px(1), px(1)));
        switchRow.removeFromLeft(switchGap);
        footswitch.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
}
