#include "PluginEditor.h"
#include "SkinImageSafety.h"
#include <BinaryData.h>
#include <cmath>
#include <array>

namespace
{
static constexpr std::array<const char*, 40> legacySkinFileNames {{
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


juce::Image artistStickerForSkin(int skin)
{
    const bool isLegacy = skin >= 29 && skin <= 68;
    const bool isNumbered = skin >= 69 && skin <= 182;
    if (!isLegacy && !isNumbered)
        return {};

    static int cachedSkin = -1;
    static juce::Image cachedImage;
    if (cachedSkin != skin || !cachedImage.isValid())
    {
        const char* imageData = nullptr;
        int imageSize = 0;
        if (isLegacy)
        {
            const auto& expectedName = legacySkinFileNames[static_cast<std::size_t>(skin - 29)];
            for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
            {
                const auto* original = BinaryData::originalFilenames[resource];
                if (original != nullptr
                    && juce::File(original).getFileName().equalsIgnoreCase(expectedName))
                {
                    imageData = BinaryData::getNamedResource(
                        BinaryData::namedResourceList[resource], imageSize);
                    break;
                }
            }
        }
        else
        {
            const int sourceId = skin - 68;
            const auto jpgName = juce::String(sourceId) + ".jpg";
            const auto pngName = juce::String(sourceId) + ".png";
            for (int resource = 0; resource < BinaryData::namedResourceListSize; ++resource)
            {
                const auto* original = BinaryData::originalFilenames[resource];
                if (original == nullptr) continue;
                const auto fileName = juce::File(original).getFileName();
                if (fileName.equalsIgnoreCase(jpgName) || fileName.equalsIgnoreCase(pngName))
                {
                    imageData = BinaryData::getNamedResource(
                        BinaryData::namedResourceList[resource], imageSize);
                    break;
                }
            }
        }

        cachedImage = imageData != nullptr && imageSize > 0
            ? SkinImageSafety::loadFromData(imageData, static_cast<std::size_t>(imageSize))
            : juce::Image{};
        cachedSkin = skin;
    }
    return cachedImage;
}

juce::Colour accentFromImage(const juce::Image& image)
{
    if (!image.isValid()) return juce::Colour(0xffc36a83);
    std::array<float, 24> weights {};
    const int sx = juce::jmax(1, image.getWidth() / 64);
    const int sy = juce::jmax(1, image.getHeight() / 64);
    for (int y = 0; y < image.getHeight(); y += sy)
        for (int x = 0; x < image.getWidth(); x += sx)
        {
            const auto pixel = image.getPixelAt(x, y);
            const float sat = pixel.getSaturation(), bri = pixel.getBrightness();
            if (sat < 0.22f || bri < 0.18f) continue;
            const int bin = juce::jlimit(0, 23, static_cast<int>(pixel.getHue() * 24.0f));
            weights[static_cast<std::size_t>(bin)] += sat * bri;
        }
    int dominant = 0;
    for (int i = 1; i < 24; ++i)
        if (weights[static_cast<std::size_t>(i)] > weights[static_cast<std::size_t>(dominant)]) dominant = i;
    if (weights[static_cast<std::size_t>(dominant)] <= 0.0f) return juce::Colour(0xffd5a5b2);
    return juce::Colour::fromHSV((static_cast<float>(dominant) + 0.5f) / 24.0f, 0.82f, 1.0f, 1.0f);
}

juce::Colour accentFromArtwork(int skin)
{
    static int cachedSkin = -1;
    static juce::Colour cachedAccent = juce::Colour(0xffc36a83);
    if (cachedSkin == skin)
        return cachedAccent;

    cachedSkin = skin;
    const auto image = artistStickerForSkin(skin);
    if (!image.isValid())
    {
        const float hue = std::fmod(static_cast<float>(skin) * 0.6180339f, 1.0f);
        cachedAccent = juce::Colour::fromHSV(hue, 0.78f, 1.0f, 1.0f);
        return cachedAccent;
    }

    std::array<float, 24> hueWeights {};
    const int stepX = juce::jmax(1, image.getWidth() / 64);
    const int stepY = juce::jmax(1, image.getHeight() / 64);
    for (int y = 0; y < image.getHeight(); y += stepY)
        for (int x = 0; x < image.getWidth(); x += stepX)
        {
            const auto pixel = image.getPixelAt(x, y);
            const float saturation = pixel.getSaturation();
            const float brightness = pixel.getBrightness();
            if (saturation < 0.28f || brightness < 0.22f)
                continue;
            const int bin = juce::jlimit(0, 23,
                static_cast<int>(pixel.getHue() * 24.0f));
            hueWeights[static_cast<std::size_t>(bin)] += saturation * brightness;
        }

    int dominantBin = 0;
    for (int i = 1; i < static_cast<int>(hueWeights.size()); ++i)
        if (hueWeights[static_cast<std::size_t>(i)]
            > hueWeights[static_cast<std::size_t>(dominantBin)])
            dominantBin = i;

    if (hueWeights[static_cast<std::size_t>(dominantBin)] <= 0.0f)
    {
        const float hue = std::fmod(static_cast<float>(skin) * 0.6180339f, 1.0f);
        cachedAccent = juce::Colour::fromHSV(hue, 0.76f, 1.0f, 1.0f);
    }
    else
    {
        const float hue = (static_cast<float>(dominantBin) + 0.5f) / 24.0f;
        cachedAccent = juce::Colour::fromHSV(hue, 0.86f, 1.0f, 1.0f);
    }
    return cachedAccent;
}

juce::Colour backgroundFor(int skin)
{
    switch (skin)
    {
        case 1: return juce::Colour(0xff11161b); // Ironworks
        case 2: return juce::Colour(0xff120b0e); // Neon Ember
        case 3: return juce::Colour(0xff100b20); // Aurora
        case 4: return juce::Colour(0xff07140f); // Cyber Pulse
        case 5: return juce::Colour(0xff10080d); // Gothic Street
        case 6: return juce::Colour(0xff201015); // Punk Riot
        case 7: return juce::Colour(0xff0c1519); // Skate Underground
        case 8: return juce::Colour(0xff100d0b); // Doom Ritual
        case 9: return juce::Colour(0xff010207); // Black Electron: near-black violet/cyan neon
        case 10: return juce::Colour(0xffd9dde1); // Porcelain Studio
        case 11: return juce::Colour(0xff080d1a); // Evanescence Gothic Emo
        case 12: return juce::Colour(0xff09070a); // Marilyn Manson Dark Gothic
        case 13: return juce::Colour(0xff07070a); // Sisters of Mercy
        case 14: return juce::Colour(0xff170b10); // My Chemical Romance
        case 15: return juce::Colour(0xff160d16); // Avril Lavigne Pop Punk
        case 16: return juce::Colour(0xff030712); // Crystal Castles
        case 17: return juce::Colour(0xff080b10); // Joy Division
        case 18: return juce::Colour(0xff090817); // SALEM Witch House
        case 19: return juce::Colour(0xff100c0c); // Ghost
        case 20: return juce::Colour(0xff09090c); // Ghostemane
        case 21: return juce::Colour(0xff1a100b); // Limp Bizkit
        case 22: return juce::Colour(0xff0b1115); // Linkin Park
        case 23: return juce::Colour(0xff0b0b0d); // Korn
        case 24: return juce::Colour(0xff0d1016); // Deftones
        case 25: return juce::Colour(0xff1a1016); // Paramore
        case 26: return juce::Colour(0xff15132a); // Dreamcore
        case 27: return juce::Colour(0xff0d1226); // Vaporwave
        case 28: return juce::Colour(0xff121313); // Industrial Archive
        default: return (skin >= 29 && skin <= 182)
            ? accentFromArtwork(skin).withSaturation(0.34f).withBrightness(0.065f)
            : juce::Colour(0xff120b0e);
    }
}
juce::Colour panelFor(int skin)
{
    switch (skin)
    {
        case 1: return juce::Colour(0xff303943);
        case 2: return juce::Colour(0xff30191e);
        case 3: return juce::Colour(0xff26143f);
        case 4: return juce::Colour(0xff173329);
        case 5: return juce::Colour(0xff32111e);
        case 6: return juce::Colour(0xff3b2020);
        case 7: return juce::Colour(0xff18323a);
        case 8: return juce::Colour(0xff29231d);
        case 9: return juce::Colour(0xff080611);
        case 10: return juce::Colour(0xfff0f2f4);
        case 11: return juce::Colour(0xff162238);
        case 12: return juce::Colour(0xff28121b);
        case 13: return juce::Colour(0xff21131b);
        case 14: return juce::Colour(0xff32111b);
        case 15: return juce::Colour(0xff322035);
        case 16: return juce::Colour(0xff0a1930);
        case 17: return juce::Colour(0xff171d25);
        case 18: return juce::Colour(0xff1d1530);
        case 19: return juce::Colour(0xff2a1c19);
        case 20: return juce::Colour(0xff1e1e25);
        case 21: return juce::Colour(0xff392018);
        case 22: return juce::Colour(0xff1b252b);
        case 23: return juce::Colour(0xff252126);
        case 24: return juce::Colour(0xff252a34);
        case 25: return juce::Colour(0xff3b1b2b);
        case 26: return juce::Colour(0xff29234a);
        case 27: return juce::Colour(0xff1c2450);
        case 28: return juce::Colour(0xff292e30);
        default: return (skin >= 29 && skin <= 182)
            ? accentFromArtwork(skin).withSaturation(0.38f).withBrightness(0.17f)
            : juce::Colour(0xff30191e);
    }
}
juce::Colour accentFor(int skin, float phase)
{
    if ((skin >= 29 && skin <= 68) || (skin >= 69 && skin <= 182))
        return accentFromArtwork(skin);

    switch (skin)
    {
        case 1: return juce::Colour(0xffc3cbd3);
        case 2: return juce::Colour(0xffff685d);
        case 3: return juce::Colour::fromHSV(0.765f + 0.018f * std::sin(phase), 0.78f, 1.0f, 1.0f);
        case 4: return juce::Colour(0xff70e5ac);
        case 5: return juce::Colour(0xffff3658);
        case 6: return juce::Colour(0xffffd34e);
        case 7: return juce::Colour(0xff49d8e8);
        case 8: return juce::Colour(0xffd6a56c);
        case 9: return juce::Colour::fromHSV(0.79f + 0.035f * std::sin(phase), 0.92f, 1.0f, 1.0f);
        case 10: return juce::Colour(0xffa66a32);
        case 11: return juce::Colour(0xff68a8e8);
        case 12: return juce::Colour(0xffc7a6a8);
        case 13: return juce::Colour(0xffa53d58);
        case 14: return juce::Colour(0xffe34c53);
        case 15: return juce::Colour(0xffff71b7);
        case 16: return juce::Colour(0xff55c9f2);
        case 17: return juce::Colour(0xffd5d9de);
        case 18: return juce::Colour(0xff8c79c8);
        case 19: return juce::Colour(0xffd9c09a);
        case 20: return juce::Colour(0xffd7dce5);
        case 21: return juce::Colour(0xffff783d);
        case 22: return juce::Colour(0xffb7d4d8);
        case 23: return juce::Colour(0xffb3a5b8);
        case 24: return juce::Colour(0xffd5a5b2);
        case 25: return juce::Colour(0xffff6d8d);
        case 26: return juce::Colour(0xfff0a8ff);
        case 27: return juce::Colour(0xff57dbe6);
        case 28: return juce::Colour(0xffd17c54);
        default: return juce::Colour(0xffff685d);
    }
}


juce::Colour skinLabelColour(juce::Colour accent, juce::Colour background) noexcept
{
    // Keep the selected skin's neon hue while ensuring readable contrast on
    // both dark chassis finishes and the light Porcelain finish.
    if (background.getPerceivedBrightness() > 0.56f)
        return accent.darker(0.46f).withSaturation(juce::jmax(0.52f, accent.getSaturation()));
    return accent.withBrightness(juce::jmax(0.88f, accent.getBrightness()));
}

juce::String artistNameForSkin(int skin)
{
    switch (skin)
    {
        case 11: return "EVANESCENCE";
        case 12: return "MARILYN MANSON";
        case 13: return "THE SISTERS OF MERCY";
        case 14: return "MY CHEMICAL ROMANCE";
        case 15: return "AVRIL LAVIGNE";
        case 16: return "CRYSTAL CASTLES";
        case 17: return "JOY DIVISION";
        case 18: return "SALEM";
        case 19: return "GHOST";
        case 20: return "GHOSTEMANE";
        case 21: return "LIMP BIZKIT";
        case 22: return "LINKIN PARK";
        case 23: return "KORN";
        case 24: return "DEFTONES";
        case 25: return "PARAMORE";
        case 26: return "DREAMCORE ARCHIVE";
        case 27: return "VAPORWAVE ARCHIVE";
        default: return "INDUSTRIAL ARCHIVE";
    }
}

juce::String albumNameForSkin(int skin, bool second)
{
    switch (skin)
    {
        case 11: return second ? "THE OPEN DOOR" : "FALLEN";
        case 12: return second ? "MECHANICAL ANIMALS" : "ANTICHRIST SUPERSTAR";
        case 13: return second ? "FIRST AND LAST..." : "FLOODLAND";
        case 14: return second ? "THE BLACK PARADE" : "THREE CHEERS";
        case 15: return second ? "UNDER MY SKIN" : "LET GO";
        case 16: return second ? "CRYSTAL CASTLES" : "(II)";
        case 17: return second ? "CLOSER" : "UNKNOWN PLEASURES";
        case 18: return second ? "FIRES IN HEAVEN" : "KING NIGHT";
        case 19: return second ? "PREQUELLE" : "MELIORA";
        case 20: return second ? "ANTI-ICON" : "N/O/I/S/E";
        case 21: return second ? "CHOCOLATE STARFISH" : "SIGNIFICANT OTHER";
        case 22: return second ? "METEORA" : "HYBRID THEORY";
        case 23: return second ? "ISSUES" : "FOLLOW THE LEADER";
        case 24: return second ? "AROUND THE FUR" : "WHITE PONY";
        case 25: return second ? "BRAND NEW EYES" : "RIOT!";
        case 26: return second ? "LIMINAL DREAMS" : "DREAM MOTEL";
        case 27: return second ? "MARBLE DREAMS" : "VHS PARADISE";
        default: return second ? "PRETTY HATE MACHINE" : "THE DOWNWARD SPIRAL";
    }
}

void drawAlbumSticker(juce::Graphics& g, juce::Rectangle<float> r, float angle,
                      juce::Colour accent, int skin, const juce::String& album)
{
    juce::Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::rotation(angle, r.getCentreX(), r.getCentreY()));
    g.setColour(juce::Colours::black.withAlpha(0.62f));
    g.fillRoundedRectangle(r.translated(3.0f, 4.0f), 4.0f);
    const auto paper = skin == 15 || skin == 25 ? juce::Colour(0xfff1dce7)
        : skin == 26 ? juce::Colour(0xffd8d1ee)
        : skin == 27 ? juce::Colour(0xffd5e5ee)
        : juce::Colour(0xffd8d4d0);
    g.setColour(paper.withAlpha(0.96f));
    g.fillRoundedRectangle(r, 3.0f);
    g.setColour(juce::Colours::white.withAlpha(0.68f));
    g.drawRoundedRectangle(r.reduced(1.0f), 3.0f, 1.0f);
    auto art = r.reduced(5.0f);
    art.removeFromBottom(juce::jmax(12.0f, r.getHeight() * 0.22f));
    g.setGradientFill(juce::ColourGradient(accent.brighter(0.42f), art.getTopLeft(),
        juce::Colour(0xff080a12), art.getBottomRight(), false));
    g.fillRect(art);
    const float cx = art.getCentreX(), cy = art.getCentreY();
    g.setColour(juce::Colours::white.withAlpha(0.16f));
    for (int i = 0; i < 5; ++i)
        g.drawLine(art.getX() + i * art.getWidth() * 0.22f, art.getY(),
                   art.getRight() - i * art.getWidth() * 0.11f, art.getBottom(), 0.8f);
    g.setColour(accent.withAlpha(0.78f));
    if (skin == 11 || skin == 16 || skin == 26)
    {
        g.fillEllipse(cx - art.getWidth() * 0.20f, cy - art.getHeight() * 0.22f,
                      art.getWidth() * 0.20f, art.getHeight() * 0.34f);
        g.fillEllipse(cx, cy - art.getHeight() * 0.22f,
                      art.getWidth() * 0.20f, art.getHeight() * 0.34f);
        g.fillRect(cx - 1.2f, cy - art.getHeight() * 0.20f, 2.4f, art.getHeight() * 0.50f);
    }
    else if (skin == 13 || skin == 19 || skin == 18)
    {
        juce::Path crest;
        crest.startNewSubPath(cx, art.getY() + 3.0f);
        crest.lineTo(cx + art.getWidth() * 0.25f, cy);
        crest.lineTo(cx, art.getBottom() - 3.0f);
        crest.lineTo(cx - art.getWidth() * 0.25f, cy);
        crest.closeSubPath();
        g.strokePath(crest, juce::PathStrokeType(2.0f));
        g.drawLine(cx, art.getY() + 5.0f, cx, art.getBottom() - 4.0f, 1.2f);
    }
    else if (skin == 17 || skin == 22 || skin == 28)
    {
        juce::Path waveform;
        waveform.startNewSubPath(art.getX() + 3.0f, cy);
        for (int i = 1; i < 18; ++i)
        {
            const float x = art.getX() + art.getWidth() * static_cast<float>(i) / 18.0f;
            const float y = cy + std::sin(static_cast<float>(i) * 1.7f + skin) * art.getHeight() * 0.30f;
            waveform.lineTo(x, y);
        }
        g.strokePath(waveform, juce::PathStrokeType(1.7f));
    }
    else if (skin == 20 || skin == 23 || skin == 24)
    {
        g.drawEllipse(cx - art.getWidth() * 0.22f, cy - art.getHeight() * 0.25f,
                      art.getWidth() * 0.44f, art.getHeight() * 0.48f, 2.0f);
        g.fillEllipse(cx - art.getWidth() * 0.12f, cy - art.getHeight() * 0.04f, 3.0f, 3.0f);
        g.fillEllipse(cx + art.getWidth() * 0.08f, cy - art.getHeight() * 0.04f, 3.0f, 3.0f);
    }
    else if (skin == 14 || skin == 15 || skin == 21 || skin == 25)
    {
        juce::Path star;
        for (int i = 0; i < 10; ++i)
        {
            const float a = -juce::MathConstants<float>::halfPi
                + juce::MathConstants<float>::pi * static_cast<float>(i) / 5.0f;
            const float rr = (i % 2 == 0 ? 1.0f : 0.42f) * art.getHeight() * 0.36f;
            const juce::Point<float> pt(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
            if (i == 0) star.startNewSubPath(pt); else star.lineTo(pt);
        }
        star.closeSubPath();
        g.fillPath(star);
    }
    else
    {
        g.drawEllipse(cx - art.getWidth() * 0.25f, cy - art.getHeight() * 0.25f,
                      art.getWidth() * 0.50f, art.getHeight() * 0.50f, 1.8f);
        g.drawLine(art.getX() + 3.0f, art.getBottom() - 4.0f,
                   art.getRight() - 3.0f, art.getY() + 4.0f, 1.4f);
    }
    auto caption = r.removeFromBottom(juce::jmax(12.0f, r.getHeight() * 0.22f));
    g.setColour(juce::Colour(0xff15151b));
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(5.5f, caption.getHeight() * 0.52f)).withStyle("Bold")));
    g.drawFittedText(album, caption.toNearestInt().reduced(2, 0), juce::Justification::centred, 1);
}

void drawArtistCollage(juce::Graphics& g, juce::Rectangle<float> b, int skin,
                       juce::Colour accent, float phase)
{
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(b.toNearestInt());
    const float w = b.getWidth(), h = b.getHeight();
    for (int i = 0; i < 22; ++i)
    {
        const float y = b.getY() + h * static_cast<float>(i) / 22.0f;
        g.setColour(juce::Colours::white.withAlpha(0.012f));
        g.drawLine(b.getX() + 8.0f, y, b.getRight() - 8.0f, y, 0.6f);
    }
    auto tape = juce::Rectangle<float>(b.getX() + w * 0.38f, b.getY() + h * 0.13f,
                                       w * 0.34f, h * 0.055f);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.fillRect(tape);
    g.setColour(accent.withAlpha(0.24f));
    g.drawLine(tape.getX() + 5.0f, tape.getY() + 2.0f, tape.getRight() - 5.0f,
               tape.getBottom() - 2.0f, 1.0f);

    const float cardW = juce::jlimit(78.0f, 150.0f, w * 0.145f);
    const float cardH = juce::jlimit(88.0f, 178.0f, h * 0.36f);
    drawAlbumSticker(g, { b.getX() + w * 0.055f, b.getY() + h * 0.18f, cardW, cardH },
                     -0.095f, accent, skin, albumNameForSkin(skin, false));
    drawAlbumSticker(g, { b.getX() + w * 0.78f - cardW * 0.45f, b.getY() + h * 0.42f,
                          cardW * 0.88f, cardH * 0.88f },
                     0.105f, accent.brighter(0.25f), skin, albumNameForSkin(skin, true));

    juce::Path scrap;
    scrap.startNewSubPath(b.getX() + w * 0.30f, b.getY() + h * 0.76f);
    scrap.lineTo(b.getX() + w * 0.50f, b.getY() + h * 0.70f);
    scrap.lineTo(b.getX() + w * 0.55f, b.getY() + h * 0.86f);
    scrap.lineTo(b.getX() + w * 0.34f, b.getY() + h * 0.91f);
    scrap.closeSubPath();
    g.setColour(accent.withAlpha(0.13f));
    g.fillPath(scrap);
    g.setColour(accent.withAlpha(0.58f));
    g.strokePath(scrap, juce::PathStrokeType(1.0f));
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(8.0f, h * 0.027f)).withStyle("Bold")));
    g.drawText(artistNameForSkin(skin), juce::Rectangle<int>(
        juce::roundToInt(b.getX() + w * 0.31f), juce::roundToInt(b.getY() + h * 0.23f),
        juce::roundToInt(w * 0.43f), juce::roundToInt(h * 0.07f)),
        juce::Justification::centred, false);

    const float cx = b.getX() + w * 0.52f;
    const float cy = b.getY() + h * 0.57f;
    g.setColour(accent.withAlpha(0.46f));
    if (skin == 11 || skin == 16 || skin == 26)
    {
        g.fillEllipse(cx - 34.0f, cy - 20.0f, 28.0f, 42.0f);
        g.fillEllipse(cx + 6.0f, cy - 20.0f, 28.0f, 42.0f);
        g.setColour(juce::Colours::white.withAlpha(0.42f));
        g.drawLine(cx, cy - 24.0f, cx, cy + 24.0f, 2.0f);
        g.drawLine(cx, cy - 18.0f, cx - 10.0f, cy - 30.0f, 1.0f);
        g.drawLine(cx, cy - 18.0f, cx + 10.0f, cy - 30.0f, 1.0f);
    }
    else if (skin == 12 || skin == 13 || skin == 19)
    {
        juce::Path bat;
        bat.startNewSubPath(cx, cy - 22.0f);
        bat.lineTo(cx - 14.0f, cy - 7.0f);
        bat.lineTo(cx - 38.0f, cy - 18.0f);
        bat.lineTo(cx - 30.0f, cy + 12.0f);
        bat.lineTo(cx - 8.0f, cy + 20.0f);
        bat.lineTo(cx, cy + 9.0f);
        bat.lineTo(cx + 8.0f, cy + 20.0f);
        bat.lineTo(cx + 30.0f, cy + 12.0f);
        bat.lineTo(cx + 38.0f, cy - 18.0f);
        bat.lineTo(cx + 14.0f, cy - 7.0f);
        bat.closeSubPath();
        g.fillPath(bat);
    }
    else if (skin == 17 || skin == 22 || skin == 28)
    {
        juce::Path wave;
        wave.startNewSubPath(cx - 58.0f, cy);
        for (int i = 1; i <= 24; ++i)
        {
            const float x = cx - 58.0f + static_cast<float>(i) * 4.8f;
            wave.lineTo(x, cy + std::sin(static_cast<float>(i) * 0.88f + phase) * (8.0f + (i % 3) * 4.0f));
        }
        g.strokePath(wave, juce::PathStrokeType(2.0f));
    }
    else if (skin == 18 || skin == 20 || skin == 23)
    {
        juce::Path sigil;
        sigil.startNewSubPath(cx, cy - 35.0f);
        sigil.lineTo(cx + 28.0f, cy + 24.0f);
        sigil.lineTo(cx, cy + 8.0f);
        sigil.lineTo(cx - 28.0f, cy + 24.0f);
        sigil.closeSubPath();
        g.strokePath(sigil, juce::PathStrokeType(2.0f));
        g.drawEllipse(cx - 17.0f, cy - 17.0f, 34.0f, 34.0f, 1.3f);
    }
    else if (skin == 21 || skin == 14 || skin == 15 || skin == 25)
    {
        juce::Path star;
        for (int i = 0; i < 10; ++i)
        {
            const float a = -juce::MathConstants<float>::halfPi
                + juce::MathConstants<float>::pi * static_cast<float>(i) / 5.0f;
            const float r = (i % 2 == 0 ? 34.0f : 14.0f);
            const juce::Point<float> pt(cx + std::cos(a) * r, cy + std::sin(a) * r);
            if (i == 0) star.startNewSubPath(pt); else star.lineTo(pt);
        }
        star.closeSubPath();
        g.fillPath(star);
    }
    else
    {
        g.drawEllipse(cx - 30.0f, cy - 30.0f, 60.0f, 60.0f, 2.0f);
        g.drawEllipse(cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, 1.0f);
        g.drawLine(cx - 38.0f, cy + 26.0f, cx + 38.0f, cy - 26.0f, 1.4f);
    }
    g.setColour(accent.withAlpha(0.24f));
    for (int i = 0; i < 7; ++i)
    {
        const float x = b.getX() + w * 0.61f + static_cast<float>(i) * 9.0f;
        const float y = b.getY() + h * 0.88f + std::sin(static_cast<float>(i) * 0.7f) * 4.0f;
        g.drawEllipse(x, y, 10.0f, 4.0f, 1.0f);
    }
}

juce::Path makeArtistKnobCap(int, float cx, float cy, float r)
{
    // Every skin uses the same true circular mechanical knob silhouette.
    // Skin identity remains expressed through materials, rim details, lighting,
    // grip marks and engraved accents drawn by drawRotarySlider().
    juce::Path cap;
    cap.addEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    return cap;
}

void drawSkinSurface(juce::Graphics& g, juce::Rectangle<float> b,
                     int skin, juce::Colour accent, float phase)
{
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(b.toNearestInt());
    const float left = b.getX(), right = b.getRight();
    const float top = b.getY(), bottom = b.getBottom();
    const float width = b.getWidth(), height = b.getHeight();

    if (skin == 1) // Ironworks: brushed, directional metal grain
    {
        for (float y = top + 5.0f; y < bottom; y += 7.0f)
        {
            g.setColour(juce::Colours::white.withAlpha(0.035f));
            g.drawLine(left + 8.0f, y, right - 8.0f, y, 0.7f);
            g.setColour(juce::Colours::black.withAlpha(0.12f));
            g.drawLine(left + 8.0f, y + 1.5f, right - 8.0f, y + 1.5f, 0.6f);
        }
    }
    else if (skin == 2) // Neon Ember: angular illuminated traces
    {
        for (int i = 0; i < 7; ++i)
        {
            const float y = top + 28.0f + static_cast<float>(i) * 31.0f;
            juce::Path trace;
            trace.startNewSubPath(left + 18.0f, y);
            trace.lineTo(left + width * 0.22f, y);
            trace.lineTo(left + width * 0.27f, y - 10.0f);
            trace.lineTo(left + width * 0.43f, y - 10.0f);
            g.setColour(accent.withAlpha(0.12f));
            g.strokePath(trace, juce::PathStrokeType(2.0f));
            g.setColour(accent.withAlpha(0.38f));
            g.fillEllipse(left + width * 0.43f - 2.0f, y - 12.0f, 4.0f, 4.0f);
        }
    }
    else if (skin == 3) // Aurora: iridescent orbital glass
    {
        const float cx = b.getCentreX(), cy = b.getCentreY();
        for (int i = 0; i < 9; ++i)
        {
            const float inset = 18.0f + static_cast<float>(i) * 17.0f;
            const auto hue = std::fmod(0.58f + 0.13f * static_cast<float>(i)
                                      + 0.025f * std::sin(phase), 1.0f);
            g.setColour(juce::Colour::fromHSV(hue, 0.55f, 1.0f, 0.11f));
            g.drawEllipse(cx - width * 0.34f - inset * 0.12f,
                          cy - height * 0.27f - inset * 0.08f,
                          width * 0.68f + inset * 0.24f,
                          height * 0.54f + inset * 0.16f, 1.1f);
        }
    }
    else if (skin == 4) // Cyber Pulse: printed circuit traces
    {
        for (int i = 0; i < 8; ++i)
        {
            const float y = top + 22.0f + static_cast<float>(i) * 34.0f;
            juce::Path trace;
            trace.startNewSubPath(right - 16.0f, y);
            trace.lineTo(right - 62.0f, y);
            trace.lineTo(right - 76.0f, y + 12.0f);
            trace.lineTo(right - 138.0f, y + 12.0f);
            g.setColour(accent.withAlpha(0.20f));
            g.strokePath(trace, juce::PathStrokeType(1.2f));
            g.setColour(accent.withAlpha(0.48f));
            g.fillEllipse(right - 142.0f, y + 8.0f, 5.0f, 5.0f);
        }
    }
    else if (skin == 5) // Gothic Street: pointed cathedral ribs
    {
        for (int i = 0; i < 5; ++i)
        {
            const float x = left + 38.0f + static_cast<float>(i) * (width - 76.0f) / 4.0f;
            juce::Path rib;
            rib.startNewSubPath(x - 25.0f, bottom - 8.0f);
            rib.lineTo(x - 25.0f, top + height * 0.30f);
            rib.quadraticTo(x, top + 3.0f, x + 25.0f, top + height * 0.30f);
            rib.lineTo(x + 25.0f, bottom - 8.0f);
            g.setColour(accent.withAlpha(0.10f));
            g.strokePath(rib, juce::PathStrokeType(2.0f));
        }
    }
    else if (skin == 6) // Punk Riot: torn-tape / hazard slashes
    {
        for (float x = left - height; x < right; x += 34.0f)
        {
            juce::Path slash;
            slash.startNewSubPath(x, top);
            slash.lineTo(x + height * 0.32f, top);
            slash.lineTo(x + height * 0.32f - height * 0.22f, bottom);
            slash.lineTo(x - height * 0.22f, bottom);
            slash.closeSubPath();
            g.setColour(juce::Colour(0xffffd34e).withAlpha(0.045f));
            g.fillPath(slash);
        }
    }
    else if (skin == 7) // Skate Underground: grippy perforated deck
    {
        for (float y = top + 13.0f; y < bottom; y += 26.0f)
            for (float x = left + 13.0f; x < right; x += 26.0f)
            {
                g.setColour(juce::Colours::black.withAlpha(0.18f));
                g.fillEllipse(x, y, 2.0f, 2.0f);
                g.setColour(juce::Colours::white.withAlpha(0.055f));
                g.fillEllipse(x + 1.0f, y + 1.0f, 1.0f, 1.0f);
            }
    }
    else if (skin == 8) // Doom Ritual: engraved concentric bronze geometry
    {
        const float cx = b.getCentreX(), cy = b.getCentreY();
        for (int i = 0; i < 6; ++i)
        {
            const float inset = 18.0f + static_cast<float>(i) * 19.0f;
            g.setColour(accent.withAlpha(0.075f));
            g.drawEllipse(cx - width * 0.40f + inset * 0.15f,
                          cy - height * 0.32f + inset * 0.12f,
                          width * 0.80f - inset * 0.30f,
                          height * 0.64f - inset * 0.24f, 1.0f);
        }
        for (int i = 0; i < 24; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 24.0f;
            const float r = juce::jmin(width, height) * 0.43f;
            g.setColour(accent.withAlpha(0.16f));
            g.drawLine(b.getCentreX() + std::cos(a) * r,
                       b.getCentreY() + std::sin(a) * r,
                       b.getCentreX() + std::cos(a) * (r - 5.0f),
                       b.getCentreY() + std::sin(a) * (r - 5.0f), 1.0f);
        }
    }
    else if (skin == 9) // Black Electron: carbon weave, recessed traces and luminous nodes
    {
        for (float y = top + 8.0f; y < bottom; y += 12.0f)
            for (float x = left + 8.0f; x < right; x += 18.0f)
            {
                const float offset = (static_cast<int>((y - top) / 12.0f) % 2) * 9.0f;
                g.setColour(juce::Colours::white.withAlpha(0.018f));
                g.drawLine(x + offset, y, x + offset + 8.0f, y + 5.0f, 0.8f);
                g.setColour(juce::Colours::black.withAlpha(0.22f));
                g.drawLine(x + offset, y + 1.2f, x + offset + 8.0f, y + 6.2f, 0.8f);
            }
        for (int i = 0; i < 6; ++i)
        {
            const float y = top + 30.0f + static_cast<float>(i) * 38.0f;
            juce::Path trace;
            trace.startNewSubPath(left + 18.0f, y + 10.0f);
            trace.lineTo(left + width * 0.18f, y + 10.0f);
            trace.lineTo(left + width * 0.22f, y - 1.0f);
            trace.lineTo(left + width * 0.40f, y - 1.0f);
            g.setColour(accent.withAlpha(0.10f));
            g.strokePath(trace, juce::PathStrokeType(4.0f));
            g.setColour(accent.withAlpha(0.66f));
            g.strokePath(trace, juce::PathStrokeType(1.0f));
            g.setColour(accent.withAlpha(0.42f));
            g.fillEllipse(left + width * 0.40f - 3.0f, y - 4.0f, 6.0f, 6.0f);
        }
    }
    else if (skin >= 11 && skin <= 28)
    {
        drawArtistCollage(g, b, skin, accent, phase);
    }
    else if (skin >= 29 && skin <= 182)
    {
        // Dark brushed-metal base for image-led chassis decal finishes.
        for (float y = top + 8.0f; y < bottom; y += 7.0f)
        {
            g.setColour(juce::Colours::white.withAlpha(0.025f));
            g.drawLine(left + 8.0f, y, right - 8.0f, y, 0.6f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.20f));
        g.drawRoundedRectangle(b.reduced(9.0f), 12.0f, 1.0f);
    }
    else // Porcelain Studio: satin ceramic, fine engraved pinstripes and warm inlays
    {
        for (float y = top + 9.0f; y < bottom; y += 15.0f)
        {
            g.setColour(juce::Colours::white.withAlpha(0.72f));
            g.drawLine(left + 10.0f, y, right - 10.0f, y, 0.8f);
            g.setColour(juce::Colour(0xff7c8790).withAlpha(0.10f));
            g.drawLine(left + 10.0f, y + 1.4f, right - 10.0f, y + 1.4f, 0.7f);
        }
        const float cx = b.getCentreX(), cy = b.getCentreY();
        for (int i = 0; i < 7; ++i)
        {
            const float inset = 16.0f + static_cast<float>(i) * 14.0f;
            g.setColour(accent.withAlpha(0.10f));
            g.drawRoundedRectangle(b.reduced(inset), 7.0f, 0.8f);
        }
        g.setColour(accent.withAlpha(0.20f));
        g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
    }

    // Shared multi-pass clearcoat and bevel: the texture reads as a physical
    // laminated surface instead of flat vector decoration.
    const auto highlight = skin == 10 ? juce::Colours::white : juce::Colours::white;
    g.setColour(highlight.withAlpha(skin == 10 ? 0.42f : 0.10f));
    g.drawRoundedRectangle(b.reduced(2.0f), 8.0f, 1.0f);
    g.setColour(juce::Colours::black.withAlpha(skin == 10 ? 0.07f : 0.30f));
    g.drawRoundedRectangle(b.reduced(4.0f), 6.0f, 1.2f);
    juce::ColourGradient clearcoat(juce::Colours::white.withAlpha(skin == 10 ? 0.22f : 0.075f),
        b.getX(), b.getY(), juce::Colours::transparentBlack, b.getX(), b.getY() + height * 0.58f, false);
    g.setGradientFill(clearcoat);
    g.fillRoundedRectangle(b.reduced(3.0f), 7.0f);
}


void drawKnobStyleDetails(juce::Graphics& g, int style, float cx, float cy,
                          float r, float angle, float position, juce::Colour accent)
{
    const auto steel = juce::Colour(0xffcbd3dc);
    const auto darkSteel = juce::Colour(0xff343b45);
    const auto face = juce::Rectangle<float>(cx - r * 0.82f, cy - r * 0.82f,
                                               r * 1.64f, r * 1.64f);
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(face.toNearestInt());
    switch (juce::jlimit(0, 13, style))
    {
        case 0: case 13:
        {
            const int count = style == 0 ? 32 : 44;
            for (int i = 0; i < count; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / count;
                const float inner = style == 0 ? 0.78f : 0.74f;
                const float outer = style == 0 ? 0.96f : 0.99f;
                g.setColour((i % 2 == 0 ? steel : juce::Colours::black)
                    .withAlpha(i % 2 == 0 ? 0.50f : 0.62f));
                g.drawLine(cx + std::cos(a) * r * inner, cy + std::sin(a) * r * inner,
                           cx + std::cos(a) * r * outer, cy + std::sin(a) * r * outer,
                           style == 0 ? 0.9f : 1.35f);
            }
            g.setColour(steel.withAlpha(0.52f));
            g.drawEllipse(cx-r*0.77f,cy-r*0.77f,r*1.54f,r*1.54f,1.0f);
            break;
        }
        case 1:
        {
            g.setColour(accent.withAlpha(0.20f));
            g.fillEllipse(cx-r*0.68f,cy-r*0.68f,r*1.36f,r*1.36f);
            for (int i=0;i<18;++i) {
                const float a=juce::MathConstants<float>::twoPi*i/18.0f;
                g.setColour(steel.withAlpha(i%3==0?0.52f:0.20f));
                g.drawLine(cx+std::cos(a)*r*0.62f,cy+std::sin(a)*r*0.62f,
                           cx+std::cos(a)*r*0.76f,cy+std::sin(a)*r*0.76f,i%3==0?1.2f:0.7f);
            }
            g.setColour(juce::Colours::white.withAlpha(0.50f));
            g.drawEllipse(cx-r*0.68f,cy-r*0.68f,r*1.36f,r*1.36f,1.0f);
            break;
        }
        case 2:
        {
            juce::Path pointer;
            pointer.startNewSubPath(cx-r*0.15f,cy+r*0.28f);
            pointer.lineTo(cx-r*0.13f,cy-r*0.10f);
            pointer.quadraticTo(cx-r*0.12f,cy-r*0.60f,cx,cy-r*0.76f);
            pointer.quadraticTo(cx+r*0.12f,cy-r*0.60f,cx+r*0.13f,cy-r*0.10f);
            pointer.lineTo(cx+r*0.15f,cy+r*0.28f);
            pointer.quadraticTo(cx,cy+r*0.42f,cx-r*0.15f,cy+r*0.28f);
            pointer.closeSubPath();
            pointer.applyTransform(juce::AffineTransform::rotation(angle,cx,cy));
            g.setColour(juce::Colours::black.withAlpha(0.70f));
            g.fillPath(pointer,juce::AffineTransform::translation(1.0f,2.0f));
            g.setGradientFill(juce::ColourGradient(steel,cx-r*0.18f,cy-r*0.42f,
                darkSteel,cx+r*0.18f,cy+r*0.38f,false));
            g.fillPath(pointer);
            g.setColour(juce::Colours::white.withAlpha(0.70f));
            g.strokePath(pointer,juce::PathStrokeType(1.0f));
            break;
        }
        case 3:
        {
            g.setColour(juce::Colour(0xff090b10).withAlpha(0.58f));
            g.drawEllipse(cx-r*0.70f,cy-r*0.70f,r*1.40f,r*1.40f,2.0f);
            for(int i=0;i<8;++i){const float a=juce::MathConstants<float>::twoPi*i/8.0f;
                g.setColour(juce::Colours::white.withAlpha(0.16f));
                g.drawLine(cx+std::cos(a)*r*0.42f,cy+std::sin(a)*r*0.42f,
                           cx+std::cos(a)*r*0.76f,cy+std::sin(a)*r*0.76f,1.0f);}
            break;
        }
        case 4:
        {
            for(int i=0;i<12;++i){const float a=juce::MathConstants<float>::twoPi*i/12.0f;
                const float px=cx+std::cos(a)*r*0.64f,py=cy+std::sin(a)*r*0.64f;
                g.setColour(juce::Colours::black.withAlpha(0.42f));
                g.drawLine(px-std::sin(a)*r*0.10f,py+std::cos(a)*r*0.10f,
                           px+std::sin(a)*r*0.10f,py-std::cos(a)*r*0.10f,2.0f);}
            break;
        }
        case 5:
        {
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.40f),
                cx-r*0.30f,cy-r*0.48f,darkSteel.withAlpha(0.24f),cx+r*0.30f,cy+r*0.56f,false));
            g.fillEllipse(cx-r*0.70f,cy-r*0.70f,r*1.40f,r*1.40f);
            g.setColour(juce::Colours::white.withAlpha(0.60f));
            g.drawEllipse(cx-r*0.70f,cy-r*0.70f,r*1.40f,r*1.40f,1.1f);
            g.setColour(juce::Colours::white.withAlpha(0.18f));
            g.fillEllipse(cx-r*0.40f,cy-r*0.50f,r*0.50f,r*0.20f);
            break;
        }
        case 6:
        {
            g.setColour(darkSteel.withAlpha(0.58f));g.drawEllipse(cx-r*0.78f,cy-r*0.30f,r*1.56f,r*0.60f,2.0f);
            g.setColour(steel.withAlpha(0.42f));g.drawEllipse(cx-r*0.60f,cy-r*0.60f,r*1.20f,r*1.20f,1.2f);
            g.setColour(accent.withAlpha(0.62f));g.drawEllipse(cx-r*0.38f,cy-r*0.38f,r*0.76f,r*0.76f,1.0f);
            break;
        }
        case 7:
        {
            g.setColour(steel.withAlpha(0.72f));g.drawEllipse(cx-r*0.74f,cy-r*0.74f,r*1.48f,r*1.48f,2.4f);
            g.setColour(juce::Colours::black.withAlpha(0.30f));g.drawEllipse(cx-r*0.54f,cy-r*0.54f,r*1.08f,r*1.08f,1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.50f));g.drawEllipse(cx-r*0.34f,cy-r*0.34f,r*0.68f,r*0.68f,1.0f);
            break;
        }
        case 8:
        {
            juce::Path engraving;engraving.startNewSubPath(cx-r*0.48f,cy+r*0.34f);
            engraving.lineTo(cx-r*0.34f,cy-r*0.08f);
            engraving.quadraticTo(cx,cy-r*0.58f,cx+r*0.34f,cy-r*0.08f);
            engraving.lineTo(cx+r*0.48f,cy+r*0.34f);engraving.closeSubPath();
            g.setColour(steel.withAlpha(0.62f));g.strokePath(engraving,juce::PathStrokeType(1.4f));
            g.setColour(accent.withAlpha(0.35f));g.drawLine(cx-r*0.42f,cy+r*0.42f,cx+r*0.42f,cy+r*0.42f,1.2f);
            break;
        }
        case 9:
        {
            for(int i=0;i<48;++i){const float a=juce::MathConstants<float>::twoPi*i/48.0f;
                g.setColour(juce::Colours::white.withAlpha(i%2==0?0.44f:0.18f));
                g.drawLine(cx+std::cos(a)*r*0.55f,cy+std::sin(a)*r*0.55f,
                           cx+std::cos(a)*r*0.82f,cy+std::sin(a)*r*0.82f,0.7f);}
            break;
        }
        case 10: case 12:
        {
            const int count=style==10?16:24;
            const int lit=juce::jlimit(0,count,juce::roundToInt(position*count));
            for(int i=0;i<count;++i){const float a=-juce::MathConstants<float>::halfPi+
                juce::MathConstants<float>::twoPi*static_cast<float>(i)/count;
                const float px=cx+std::cos(a)*r*0.70f,py=cy+std::sin(a)*r*0.70f;
                const bool on=i<lit;
                if(style==12&&on){g.setColour(accent.withAlpha(0.18f));g.fillEllipse(px-4,py-4,8,8);}
                g.setColour(on?accent.brighter(0.62f):darkSteel.withAlpha(0.82f));
                g.fillRoundedRectangle(px-1.3f,py-2.4f,2.6f,4.8f,1.2f);}
            break;
        }
        case 11:
        {
            g.setColour(darkSteel.withAlpha(0.72f));g.drawEllipse(cx-r*0.90f,cy-r*0.90f,r*1.80f,r*1.80f,2.0f);
            g.setColour(steel.withAlpha(0.62f));g.drawEllipse(cx-r*0.78f,cy-r*0.78f,r*1.56f,r*1.56f,1.2f);
            for(int i=0;i<20;++i){const float a=juce::MathConstants<float>::twoPi*i/20.0f;
                g.setColour(juce::Colours::black.withAlpha(0.40f));
                g.drawLine(cx+std::cos(a)*r*0.82f,cy+std::sin(a)*r*0.82f,
                           cx+std::cos(a)*r*0.91f,cy+std::sin(a)*r*0.91f,1.0f);}
            break;
        }
        default: break;
    }
}



void styleKnob(juce::Slider& s, juce::Colour accent, juce::Colour text)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    // The value field is intentionally editable: click it to type an exact value.
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
    s.setTextBoxIsEditable(true);
    s.setTooltip("Single-click the value to type; press Enter to apply.");
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff55505a));
    s.setColour(juce::Slider::thumbColourId, text);
    s.setColour(juce::Slider::textBoxTextColourId, text);
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff111318));
    s.setColour(juce::Slider::textBoxOutlineColourId, accent.withAlpha(0.45f));
}
}

juce::Font GBDVMaterialLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return juce::Font(juce::FontOptions(juce::jmax(11.0f, 14.0f * uiScale)).withStyle("Bold"));
}

juce::Font GBDVMaterialLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    const float size = juce::jmin(16.0f * uiScale, static_cast<float>(buttonHeight) * 0.78f);
    return juce::Font(juce::FontOptions(juce::jmax(9.5f, size)).withStyle("Bold"));
}

void GBDVMaterialLookAndFeel::setMaterial(int skin, float phase) noexcept
{
    currentSkin = juce::jlimit(1, 182, skin);
    animationPhase = phase;
}

juce::Colour GBDVMaterialLookAndFeel::currentAccent() const noexcept
{
    return accentOverride.isTransparent()
        ? accentFor(currentSkin, animationPhase) : accentOverride;
}

juce::Label* GBDVMaterialLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    // One left-click opens the editor. A second click is not required.
    // Losing focus commits the typed value instead of silently discarding it.
    label->setEditable(true, false, false);
    label->setJustificationType(juce::Justification::centred);
    return label;
}

void GBDVMaterialLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                    const juce::Colour& backgroundColour,
                                                    bool highlighted, bool down)
{
    auto* textButton = dynamic_cast<juce::TextButton*>(&button);
    const auto text = textButton != nullptr ? textButton->getButtonText() : juce::String();

    // Dedicated stompbox-style master footswitch: recessed metal bezel,
    // raised knurled actuator, and a state-linked pilot lamp.
    if (button.getName() == "master-footswitch")
    {
        auto r = button.getLocalBounds().toFloat().reduced(3.0f);
        const auto centre = r.getCentre();
        const float radius = juce::jmin(r.getWidth(), r.getHeight()) * 0.46f;
        const bool active = button.getToggleState();
        g.setColour(juce::Colours::black.withAlpha(0.78f));
        g.fillEllipse(centre.x - radius, centre.y - radius + 3.0f,
                      radius * 2.0f, radius * 2.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffc7cbd0),
            centre.x - radius, centre.y - radius,
            juce::Colour(0xff34383e), centre.x + radius, centre.y + radius, false));
        g.fillEllipse(centre.x - radius, centre.y - radius,
                      radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colour(0xff090a0d));
        g.drawEllipse(centre.x - radius + 2.0f, centre.y - radius + 2.0f,
                      radius * 2.0f - 4.0f, radius * 2.0f - 4.0f, 3.0f);
        const float capRadius = radius * (down ? 0.68f : 0.73f);
        auto cap = juce::Rectangle<float>(centre.x - capRadius, centre.y - capRadius,
                                          capRadius * 2.0f, capRadius * 2.0f)
                       .translated(0.0f, down ? 1.5f : 0.0f);
        g.setGradientFill(juce::ColourGradient(
            down ? juce::Colour(0xff555960) : juce::Colour(0xffaeb4bb),
            cap.getTopLeft(), juce::Colour(0xff282c32), cap.getBottomRight(), false));
        g.fillEllipse(cap);
        g.setColour(juce::Colours::white.withAlpha(0.32f));
        g.drawEllipse(cap.reduced(1.0f), 1.2f);
        for (int tick = 0; tick < 16; ++tick)
        {
            const float a = juce::MathConstants<float>::twoPi * tick / 16.0f;
            const float inner = radius * 0.80f, outer = radius * 0.91f;
            g.setColour(juce::Colours::black.withAlpha(0.42f));
            g.drawLine(centre.x + std::cos(a) * inner, centre.y + std::sin(a) * inner,
                       centre.x + std::cos(a) * outer, centre.y + std::sin(a) * outer, 1.0f);
        }
        const auto lamp = active ? accentFor(currentSkin, animationPhase)
                                : juce::Colour(0xff51464b);
        g.setColour(lamp.withAlpha(active ? 0.28f : 0.10f));
        g.fillEllipse(centre.x - 6.0f, centre.y - radius * 0.48f - 6.0f, 12.0f, 12.0f);
        g.setColour(lamp);
        g.fillEllipse(centre.x - 3.2f, centre.y - radius * 0.48f - 3.2f, 6.4f, 6.4f);
        return;
    }

    if (button.getName() == "slot-footswitch")
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
        const auto centre = bounds.getCentre();
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.39f;
        const bool active = button.getToggleState();
        const bool available = button.isEnabled();
        const auto glow = accentFor(currentSkin, animationPhase);
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillEllipse(centre.x - radius, centre.y - radius + 2.0f,
                      radius * 2.0f, radius * 2.0f);
        g.setGradientFill(juce::ColourGradient(
            available ? juce::Colour(0xffaeb5bf) : juce::Colour(0xff666a70),
            centre.x - radius, centre.y - radius,
            juce::Colour(0xff252a31), centre.x + radius, centre.y + radius, false));
        g.fillEllipse(centre.x - radius, centre.y - radius,
                      radius * 2.0f, radius * 2.0f);
        g.setColour(glow.withAlpha(active && available ? 0.92f : 0.16f));
        g.drawEllipse(centre.x - radius + 1.5f, centre.y - radius + 1.5f,
                      radius * 2.0f - 3.0f, radius * 2.0f - 3.0f, 1.6f);
        const float capRadius = radius * (down ? 0.61f : 0.67f);
        const auto cap = juce::Rectangle<float>(centre.x - capRadius, centre.y - capRadius,
            capRadius * 2.0f, capRadius * 2.0f).translated(0.0f, down ? 1.2f : 0.0f);
        g.setGradientFill(juce::ColourGradient(
            available ? juce::Colour(0xffd5d9de) : juce::Colour(0xff777b82),
            cap.getTopLeft(), juce::Colour(0xff343941), cap.getBottomRight(), false));
        g.fillEllipse(cap);
        g.setColour(juce::Colours::white.withAlpha(available ? 0.42f : 0.12f));
        g.drawEllipse(cap.reduced(0.8f), 1.0f);
        const auto lamp = active && available ? glow.brighter(0.48f) : juce::Colour(0xff57535a);
        g.setColour(lamp.withAlpha(active && available ? 0.28f : 0.08f));
        g.fillEllipse(centre.x - 4.5f, bounds.getY() + 1.0f, 9.0f, 9.0f);
        g.setColour(lamp.withAlpha(active && available ? 1.0f : 0.35f));
        g.fillEllipse(centre.x - 2.2f, bounds.getY() + 3.3f, 4.4f, 4.4f);
        return;
    }

    const bool hardwareKey = text == "ADD FX" || text == "DELETE"
        || text == "MOVE LEFT" || text == "MOVE RIGHT"
        || text == "PAGE PREV" || text == "PAGE NEXT";
    if (!hardwareKey)
    {
        juce::LookAndFeel_V4::drawButtonBackground(g, button, backgroundColour, highlighted, down);
        return;
    }

    auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool enabled = button.isEnabled();
    const auto glow = accentFor(currentSkin, animationPhase);
    const auto silicone = enabled ? panelFor(currentSkin).brighter(0.34f)
                                  : panelFor(currentSkin).darker(0.28f);

    // Skin-aware soft-touch cap with a restrained matching underglow and recessed socket.
    g.setColour(glow.withAlpha(enabled ? (highlighted ? 0.30f : 0.19f) : 0.045f));
    g.fillRoundedRectangle(bounds.expanded(3.0f), 10.0f);
    g.setColour(juce::Colours::black.withAlpha(enabled ? 0.78f : 0.38f));
    g.fillRoundedRectangle(bounds.translated(0.0f, down ? 1.0f : 3.0f), 7.5f);
    const auto top = down ? silicone.darker(0.055f) : silicone;
    const auto bottom = enabled ? juce::Colour(0xffd9d6dc) : juce::Colour(0xff77747a);
    g.setGradientFill(juce::ColourGradient(top, bounds.getTopLeft(),
        bottom, bounds.getBottomLeft(), false));
    g.fillRoundedRectangle(bounds.translated(0.0f, down ? 1.0f : 0.0f), 7.5f);
    g.setColour(juce::Colours::white.withAlpha(enabled ? 0.92f : 0.22f));
    g.drawRoundedRectangle(bounds.reduced(0.8f), 6.7f, 1.1f);
    g.setColour(glow.withAlpha(enabled ? 0.82f : 0.16f));
    g.drawRoundedRectangle(bounds.reduced(1.8f), 6.0f, 0.8f);
    auto gloss = bounds.reduced(4.0f);
    gloss.setHeight(juce::jmax(2.0f, gloss.getHeight() * 0.22f));
    g.setColour(juce::Colours::white.withAlpha(enabled && !down ? 0.72f : 0.18f));
    g.fillRoundedRectangle(gloss, 2.5f);

    const auto pilot = enabled ? glow.brighter(0.48f) : juce::Colour(0xff77727a);
    g.setColour(pilot.withAlpha(enabled ? 0.30f : 0.08f));
    g.fillEllipse(bounds.getRight() - 12.0f, bounds.getY() + 4.0f, 9.0f, 9.0f);
    g.setColour(pilot.withAlpha(enabled ? 1.0f : 0.38f));
    g.fillEllipse(bounds.getRight() - 9.0f, bounds.getY() + 7.0f, 3.0f, 3.0f);
}

void GBDVMaterialLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                                float pos, float start, float end, juce::Slider& s)
{
    const bool isModuleSelector = s.getName() == "effects-selector";
    const float d = static_cast<float>(juce::jmin(w, h));
    const float r = d * (isModuleSelector ? 0.32f : 0.36f);
    const float cx = x + w * 0.5f, cy = y + h * (isModuleSelector ? 0.50f : 0.43f);
    const auto accent = s.findColour(juce::Slider::rotarySliderFillColourId);
    const auto dark = currentSkin == 1 ? juce::Colour(0xff252d35)
        : currentSkin == 3 ? juce::Colour(0xff1a102b)
        : currentSkin == 5 ? juce::Colour(0xff220c13)
        : currentSkin == 6 ? juce::Colour(0xff1a1010)
        : currentSkin == 7 ? juce::Colour(0xff0c1a21)
        : currentSkin == 8 ? juce::Colour(0xff1b1712)
        : currentSkin == 9 ? juce::Colour(0xff010108)
        : currentSkin == 10 ? juce::Colour(0xffc7cdd2)
        : juce::Colour(0xff17171d);
    const auto mid = currentSkin == 1 ? juce::Colour(0xff89939d)
        : currentSkin == 3 ? juce::Colour(0xff6c4a8f)
        : currentSkin == 5 ? juce::Colour(0xff7c273a)
        : currentSkin == 6 ? juce::Colour(0xffa33a2c)
        : currentSkin == 7 ? juce::Colour(0xff357b8c)
        : currentSkin == 8 ? juce::Colour(0xff806b4e)
        : currentSkin == 9 ? juce::Colour(0xff32106b)
        : currentSkin == 10 ? juce::Colour(0xffaeb7bf)
        : juce::Colour(0xff77727e);
    const auto light = currentSkin == 1 ? juce::Colour(0xffe0e5e9)
        : currentSkin == 3 ? juce::Colour(0xffd5b9ff)
        : currentSkin == 5 ? juce::Colour(0xffe8b3bc)
        : currentSkin == 6 ? juce::Colour(0xffffe1a0)
        : currentSkin == 7 ? juce::Colour(0xffb6f3f5)
        : currentSkin == 8 ? juce::Colour(0xffe5d1a6)
        : currentSkin == 9 ? juce::Colour(0xffc7a6ff)
        : currentSkin == 10 ? juce::Colour(0xffffffff)
        : juce::Colour(0xffaaa4b0);

    if (isModuleSelector)
    {
        for (int layer = 4; layer >= 1; --layer)
        {
            g.setColour(accent.withAlpha((0.025f + 0.012f * std::sin(animationPhase)) / layer));
            g.drawEllipse(cx-r-layer*2.4f, cy-r-layer*2.4f,
                          (r+layer*2.4f)*2.0f, (r+layer*2.4f)*2.0f, 2.0f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.fillEllipse(cx-r-4.0f, cy-r+5.0f, (r+4.0f)*2.0f, (r+4.0f)*2.0f);
    }
    else
    {
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.fillEllipse(cx-r-2.0f, cy-r+3.0f, (r+2.0f)*2.0f, (r+2.0f)*2.0f);
    }

    const float ringRadius = r * (isModuleSelector ? 1.34f : 1.22f);
    juce::Path track;
    track.addCentredArc(cx, cy, ringRadius, ringRadius, 0.0f, start, end, true);
    if (isModuleSelector)
    {
        g.setColour(accent.withAlpha(0.10f));
        g.strokePath(track, juce::PathStrokeType(10.0f, juce::PathStrokeType::curved,
            juce::PathStrokeType::rounded));
    }
    g.setColour(accent.withAlpha(isModuleSelector ? 0.24f : 0.20f));
    g.strokePath(track, juce::PathStrokeType(isModuleSelector ? 5.0f : 3.2f,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float angle = start + pos * (end-start);
    juce::Path value;
    value.addCentredArc(cx, cy, ringRadius, ringRadius, 0.0f, start, angle, true);
    if (isModuleSelector)
    {
        g.setColour(accent.withAlpha(0.22f));
        g.strokePath(value, juce::PathStrokeType(11.0f, juce::PathStrokeType::curved,
            juce::PathStrokeType::rounded));
    }
    g.setColour(accent.withAlpha(0.96f));
    g.strokePath(value, juce::PathStrokeType(isModuleSelector ? 5.4f : 3.5f,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (isModuleSelector)
    {
        for (int tick = 0; tick <= 12; ++tick)
        {
            const float a = start + (end-start) * static_cast<float>(tick) / 12.0f;
            const float inner = ringRadius + 5.0f;
            const float outer = inner + (tick % 3 == 0 ? 5.0f : 2.5f);
            g.setColour(juce::Colours::white.withAlpha(tick % 3 == 0 ? 0.62f : 0.25f));
            g.drawLine(cx + std::sin(a)*inner, cy - std::cos(a)*inner,
                       cx + std::sin(a)*outer, cy - std::cos(a)*outer, 1.1f);
        }
    }

    // The effect selector is a real rotating control surface: its entire
    // top plate, directional shadow, knurling and specular reflections rotate
    // together. The neon scale beneath it remains fixed to the chassis.
    {
        juce::Graphics::ScopedSaveState rotatingFace(g);
    if (isModuleSelector)
        g.addTransform(juce::AffineTransform::rotation(angle, cx, cy));

    if (isModuleSelector)
    {
        g.setColour(juce::Colours::black.withAlpha(0.34f));
        g.fillEllipse(cx - r + 1.0f, cy - r + 4.0f, (r - 1.0f) * 2.0f, (r - 1.0f) * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.13f));
        g.drawEllipse(cx - r * 0.94f, cy - r * 0.94f, r * 1.88f, r * 1.88f, 1.0f);
    }

    g.setGradientFill(juce::ColourGradient(light, cx-r*0.62f, cy-r*0.78f,
                                           dark, cx+r*0.78f, cy+r*0.82f, true));
    const bool usesLegacyArtistKnob = currentSkin >= 11 && currentSkin <= 28
        && !isModuleSelector;
    const auto artistCap = usesLegacyArtistKnob
        ? makeArtistKnobCap(currentSkin, cx, cy, r) : juce::Path{};
    if (usesLegacyArtistKnob)
        g.fillPath(artistCap);
    else
        g.fillEllipse(cx-r, cy-r, r*2.0f, r*2.0f);
    g.setColour(mid.withAlpha(0.92f));
    if (usesLegacyArtistKnob)
        g.strokePath(artistCap, juce::PathStrokeType(1.2f));
    else
        g.drawEllipse(cx-r+1.2f, cy-r+1.2f, (r-1.2f)*2.0f, (r-1.2f)*2.0f,
                      isModuleSelector ? 2.4f : 1.2f);
    juce::Path highlightArc;
    highlightArc.addCentredArc(cx, cy, r*0.82f, r*0.82f, 0.0f,
                               start+0.18f, end-0.18f, true);
    g.setColour(juce::Colours::white.withAlpha(0.32f));
    g.strokePath(highlightArc, juce::PathStrokeType(1.2f));

    // Subtle optical clearcoat: a soft specular hotspot and lower-edge shade
    // add lens depth without changing component bounds, hit testing or values.
    {
        const float lensRadius = r * 0.78f;
        juce::ColourGradient clearcoat(
            juce::Colours::white.withAlpha(isModuleSelector ? 0.16f : 0.12f),
            cx - r * 0.30f, cy - r * 0.43f,
            juce::Colours::transparentBlack,
            cx + r * 0.42f, cy + r * 0.46f, false);
        g.setGradientFill(clearcoat);
        g.fillEllipse(cx - lensRadius, cy - lensRadius,
                      lensRadius * 2.0f, lensRadius * 2.0f);

        juce::Path lowerBevel;
        lowerBevel.addCentredArc(cx, cy, r * 0.88f, r * 0.88f, 0.0f,
                                 0.55f, 2.48f, true);
        g.setColour(juce::Colours::black.withAlpha(0.13f));
        g.strokePath(lowerBevel, juce::PathStrokeType(isModuleSelector ? 2.0f : 1.2f));

        juce::Path upperReflection;
        upperReflection.addCentredArc(cx, cy, r * 0.88f, r * 0.88f, 0.0f,
                                      -2.55f, -0.78f, true);
        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.strokePath(upperReflection, juce::PathStrokeType(isModuleSelector ? 1.8f : 1.0f));
    }

    // Give each finish a different knob construction: machined, illuminated,
    // glass, circuit, gothic, distressed, grip-textured, or engraved.
    if (!isModuleSelector)
    {
        if (currentSkin == 1) // knurled stainless-steel rim
        {
            for (int i = 0; i < 28; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 28.0f;
                g.setColour(juce::Colours::white.withAlpha(0.30f));
                g.drawLine(cx + std::cos(a) * r * 0.84f, cy + std::sin(a) * r * 0.84f,
                           cx + std::cos(a) * r * 0.96f, cy + std::sin(a) * r * 0.96f, 1.0f);
            }
        }
        else if (currentSkin == 2) // red illuminated inner collar
        {
            g.setColour(accent.withAlpha(0.32f + 0.06f * std::sin(animationPhase)));
            g.drawEllipse(cx - r * 0.78f, cy - r * 0.78f, r * 1.56f, r * 1.56f, 2.2f);
            g.setColour(juce::Colour(0xffffb0a1).withAlpha(0.34f));
            juce::Path glowArc;
            glowArc.addCentredArc(cx, cy, r * 0.66f, r * 0.66f, 0.0f,
                                  -2.45f, -0.75f, true);
            g.strokePath(glowArc, juce::PathStrokeType(1.4f));
        }
        else if (currentSkin == 3) // layered prismatic glass rings
        {
            for (int i = 0; i < 3; ++i)
            {
                const float hue = std::fmod(0.52f + 0.17f * i + 0.02f * std::sin(animationPhase), 1.0f);
                g.setColour(juce::Colour::fromHSV(hue, 0.62f, 1.0f, 0.58f));
                juce::Path prismArc;
                const float arcRadius = r * (0.78f - i * 0.10f);
                prismArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f,
                                       -2.8f + i * 0.55f, -1.0f + i * 0.55f, true);
                g.strokePath(prismArc, juce::PathStrokeType(1.5f));
            }
        }
        else if (currentSkin == 4) // exposed electronic contact pads
        {
            for (int i = 0; i < 4; ++i)
            {
                const float a = juce::MathConstants<float>::halfPi * static_cast<float>(i);
                const float px = cx + std::cos(a) * r * 0.78f - 2.0f;
                const float py = cy + std::sin(a) * r * 0.78f - 2.0f;
                g.setColour(accent.withAlpha(0.82f));
                g.fillRect(px, py, 4.0f, 4.0f);
                g.setColour(juce::Colours::white.withAlpha(0.55f));
                g.drawRect(px, py, 4.0f, 4.0f, 0.7f);
            }
        }
        else if (currentSkin == 5) // four-point gothic crest
        {
            for (int i = 0; i < 4; ++i)
            {
                const float a = juce::MathConstants<float>::halfPi * static_cast<float>(i);
                const float px = cx + std::cos(a) * r * 0.70f;
                const float py = cy + std::sin(a) * r * 0.70f;
                juce::Path diamond;
                diamond.startNewSubPath(px, py - 3.2f);
                diamond.lineTo(px + 2.2f, py);
                diamond.lineTo(px, py + 3.2f);
                diamond.lineTo(px - 2.2f, py);
                diamond.closeSubPath();
                g.setColour(accent.withAlpha(0.75f));
                g.fillPath(diamond);
            }
        }
        else if (currentSkin == 6) // distressed diagonal grip marks
        {
            for (int i = 0; i < 9; ++i)
            {
                const float a = -2.6f + static_cast<float>(i) * 0.65f;
                const float px = cx + std::cos(a) * r * 0.73f;
                const float py = cy + std::sin(a) * r * 0.73f;
                g.setColour(juce::Colour(0xffffd34e).withAlpha(0.75f));
                g.drawLine(px - 2.0f, py + 2.0f, px + 2.0f, py - 2.0f, 1.3f);
            }
        }
        else if (currentSkin == 7) // skateboard-style radial grip grooves
        {
            for (int i = 0; i < 16; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 16.0f;
                g.setColour(juce::Colours::black.withAlpha(0.30f));
                g.drawLine(cx + std::cos(a) * r * 0.62f, cy + std::sin(a) * r * 0.62f,
                           cx + std::cos(a) * r * 0.80f, cy + std::sin(a) * r * 0.80f, 1.0f);
            }
        }
        else if (currentSkin == 8) // bronze radial engraving
        {
            for (int i = 0; i < 20; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 20.0f;
                const float inner = (i % 5 == 0 ? 0.76f : 0.82f) * r;
                g.setColour(juce::Colour(0xffe5c28a).withAlpha(i % 5 == 0 ? 0.80f : 0.40f));
                g.drawLine(cx + std::cos(a) * inner, cy + std::sin(a) * inner,
                           cx + std::cos(a) * r * 0.92f, cy + std::sin(a) * r * 0.92f,
                           i % 5 == 0 ? 1.5f : 0.8f);
            }
        }
        else if (currentSkin == 9) // machined black titanium with cyan contact inlays
        {
            for (int i = 0; i < 32; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 32.0f;
                g.setColour(juce::Colours::white.withAlpha(0.18f));
                g.drawLine(cx + std::cos(a) * r * 0.84f, cy + std::sin(a) * r * 0.84f,
                           cx + std::cos(a) * r * 0.96f, cy + std::sin(a) * r * 0.96f, 0.75f);
            }
            g.setColour(accent.withAlpha(0.70f));
            g.drawEllipse(cx - r * 0.70f, cy - r * 0.70f, r * 1.40f, r * 1.40f, 1.3f);
            for (int i = 0; i < 4; ++i)
            {
                const float a = juce::MathConstants<float>::halfPi * static_cast<float>(i);
                g.setColour(accent.withAlpha(0.90f));
                g.fillEllipse(cx + std::cos(a) * r * 0.82f - 1.8f,
                              cy + std::sin(a) * r * 0.82f - 1.8f, 3.6f, 3.6f);
            }
        }
        else if (currentSkin >= 11 && currentSkin <= 28)
        {
            g.setColour(accent.withAlpha(0.22f));
            g.fillEllipse(cx - r * 0.40f, cy - r * 0.40f, r * 0.80f, r * 0.80f);
            g.setColour(juce::Colours::white.withAlpha(0.38f));
            g.drawEllipse(cx - r * 0.40f, cy - r * 0.40f, r * 0.80f, r * 0.80f, 1.0f);
            g.setColour(accent.withAlpha(0.92f));
            if (currentSkin == 11 || currentSkin == 16 || currentSkin == 26)
            {
                g.fillEllipse(cx - r * 0.25f, cy - r * 0.15f, r * 0.22f, r * 0.28f);
                g.fillEllipse(cx + r * 0.03f, cy - r * 0.15f, r * 0.22f, r * 0.28f);
                g.drawLine(cx, cy - r * 0.18f, cx, cy + r * 0.25f, 1.5f);
            }
            else if (currentSkin == 13 || currentSkin == 18 || currentSkin == 19)
            {
                juce::Path crest;
                crest.startNewSubPath(cx, cy - r * 0.28f);
                crest.lineTo(cx + r * 0.22f, cy);
                crest.lineTo(cx, cy + r * 0.28f);
                crest.lineTo(cx - r * 0.22f, cy);
                crest.closeSubPath();
                g.strokePath(crest, juce::PathStrokeType(1.8f));
            }
            else if (currentSkin == 17 || currentSkin == 22 || currentSkin == 28)
            {
                for (int i = 0; i < 5; ++i)
                {
                    const float markerX = cx - r * 0.25f + static_cast<float>(i) * r * 0.12f;
                    const float hh = r * (0.18f + 0.12f * static_cast<float>((i * 3) % 4));
                    g.drawLine(markerX, cy + hh, markerX, cy - hh, 1.6f);
                }
            }
            else if (currentSkin == 20 || currentSkin == 23 || currentSkin == 24)
            {
                g.drawEllipse(cx - r * 0.20f, cy - r * 0.22f, r * 0.40f, r * 0.44f, 1.6f);
                g.fillEllipse(cx - r * 0.10f, cy - r * 0.04f, 2.2f, 2.2f);
                g.fillEllipse(cx + r * 0.06f, cy - r * 0.04f, 2.2f, 2.2f);
            }
            else
            {
                juce::Path star;
                for (int i = 0; i < 10; ++i)
                {
                    const float a = -juce::MathConstants<float>::halfPi
                        + juce::MathConstants<float>::pi * static_cast<float>(i) / 5.0f;
                    const float rr = (i % 2 == 0 ? r * 0.25f : r * 0.11f);
                    const juce::Point<float> pt(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
                    if (i == 0) star.startNewSubPath(pt); else star.lineTo(pt);
                }
                star.closeSubPath();
                g.fillPath(star);
            }
            g.setColour(juce::Colours::white.withAlpha(0.30f));
            g.drawLine(cx - r * 0.45f, cy - r * 0.40f, cx + r * 0.30f, cy - r * 0.55f, 1.0f);
        }
        else // satin ceramic with champagne-metal index marks
        {
            g.setColour(juce::Colour(0xff707a83).withAlpha(0.35f));
            g.drawEllipse(cx - r * 0.80f, cy - r * 0.80f, r * 1.60f, r * 1.60f, 1.0f);
            for (int i = 0; i < 24; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 24.0f;
                const float inner = (i % 3 == 0 ? 0.78f : 0.84f) * r;
                g.setColour(juce::Colour(0xffa66a32).withAlpha(i % 3 == 0 ? 0.86f : 0.42f));
                g.drawLine(cx + std::cos(a) * inner, cy + std::sin(a) * inner,
                           cx + std::cos(a) * r * 0.94f, cy + std::sin(a) * r * 0.94f,
                           i % 3 == 0 ? 1.3f : 0.7f);
            }
        }
    }
    }

    const int individualKnobStyle = static_cast<int>(
        s.getProperties().getWithDefault("knobStyle", 0));
    drawKnobStyleDetails(g, individualKnobStyle, cx, cy, r, angle, pos, accent);

    if (isModuleSelector)
    {
        // Fine radial machining on the rotating selector rim.
        juce::Graphics::ScopedSaveState rotatingRim(g);
        g.addTransform(juce::AffineTransform::rotation(angle, cx, cy));
        for (int i = 0; i < 32; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 32.0f;
            const float inner = r * 0.84f;
            const float outer = r * 0.96f;
            g.setColour(i % 2 == 0 ? juce::Colours::white.withAlpha(0.30f)
                                   : juce::Colours::black.withAlpha(0.36f));
            g.drawLine(cx + std::cos(a) * inner, cy + std::sin(a) * inner,
                       cx + std::cos(a) * outer, cy + std::sin(a) * outer, 1.15f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.68f));
        g.drawLine(cx + 1.2f, cy - r * 0.77f + 1.5f, cx + 1.2f, cy - r * 0.48f + 1.5f, 5.2f);
        g.setColour(juce::Colours::white.withAlpha(0.96f));
        g.drawLine(cx, cy - r * 0.78f, cx, cy - r * 0.48f, 2.4f);
        g.setColour(accent.brighter(0.62f));
        g.fillEllipse(cx - 2.5f, cy - r * 0.86f - 2.5f, 5.0f, 5.0f);
    }
    else
    {
        const float pointerLength = r * 0.72f;
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawLine(cx + 1.2f, cy + 1.5f, cx + std::sin(angle) * pointerLength + 1.2f,
                   cy - std::cos(angle) * pointerLength + 1.5f, 3.4f);
        g.setColour(juce::Colours::white.withAlpha(0.96f));
        g.drawLine(cx, cy, cx + std::sin(angle) * pointerLength,
                   cy - std::cos(angle) * pointerLength, 2.0f);
    }
    const float hotspotX = cx - std::sin(angle) * r * 0.28f;
    const float hotspotY = cy - std::cos(angle) * r * 0.28f;
    g.setColour(juce::Colours::white.withAlpha(isModuleSelector ? 0.17f : 0.0f));
    g.fillEllipse(hotspotX - r * 0.20f, hotspotY - r * 0.12f,
                  r * 0.40f, r * 0.24f);
    g.setColour(accent.brighter(0.55f));
    g.fillEllipse(cx - 2.6f, cy - 2.6f, 5.2f, 5.2f);
}

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor& p)
    : juce::AudioProcessorEditor(p), processorRef(p), pedalboard(p)
{
    addAndMakeVisible(pedalboard);
    addAndMakeVisible(aiStudio);
    aiStudio.setVisible(false);
    scaleContextListener.onPopup = [this](const juce::MouseEvent& event)
    {
        if (dynamic_cast<const GBDVKnobSlider*>(event.originalComponent) != nullptr)
            return; // Rotary controls own their right-click finish menus.
        showScaleContextMenu(event);
    };
    addMouseListener(&scaleContextListener, true);
    titleLabel.setText("HUNTERICE RECORDS   /   GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    modeLabel.setText("WORKSPACE", juce::dontSendNotification);
    modeLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(modeLabel);
    modeSelector.addItem("PEDALBOARD", 1);
    modeSelector.addItem("MODULAR RACK", 2);
    // Modular Rack is temporarily retired from the user-facing workspace.
    // Keep the legacy state/API intact so old projects remain loadable.
    modeSelector.setSelectedId(1, juce::dontSendNotification);
    processorRef.setWorkspaceMode(1);
    modularRack = false;
    pedalboard.setDisplayMode(false);
    modeSelector.setVisible(false);
    modeLabel.setVisible(false);
    modeSelector.onChange = [this]
    {
        modularRack = modeSelector.getSelectedId() == 2;
        processorRef.setWorkspaceMode(modeSelector.getSelectedId());
        pedalboard.setDisplayMode(modularRack);
        resized();
        repaint();
    };
    modeSelector.setLookAndFeel(&materialLookAndFeel);
    addAndMakeVisible(modeSelector);

    skinLabel.setText("CHASSIS", juce::dontSendNotification);
    skinLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(skinLabel);
    skinLabel.setVisible(false);
    skinSelector.addItem("IRONWORKS", 1);
    skinSelector.addItem("NEON EMBER", 2);
    skinSelector.addItem("AURORA", 3);
    skinSelector.addItem("CYBER PULSE", 4);
    skinSelector.addItem("GOTHIC STREET", 5);
    skinSelector.addItem("PUNK RIOT", 6);
    skinSelector.addItem("SKATE UNDERGROUND", 7);
    skinSelector.addItem("DOOM RITUAL", 8);
    skinSelector.addItem("BLACK ELECTRON", 9);
    skinSelector.addItem("PORCELAIN STUDIO", 10);
    skinSelector.onChange = [this]
    {
        const int id = skinSelector.getSelectedId();
        if (id <= 0) return;
        processorRef.setUiSkinId(id);
        artworkSelector.setSelectedId(0, juce::dontSendNotification);
        processorRef.setCustomSkinData({});
        customSkinImage = {};

        applySkin();
    };
    skinSelector.setLookAndFeel(&materialLookAndFeel);
    addAndMakeVisible(skinSelector);
    skinSelector.setVisible(false);

    artworkLabel.setText("SKINS", juce::dontSendNotification);
    artworkLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(artworkLabel);
    artworkLabel.setVisible(false);
    // Only the curated 114-image collection is user-selectable. Legacy IDs remain
    // renderable for old projects, preserving saved-session compatibility.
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
                const auto displayName = item.getProperty("displayName", {}).toString();
                if (id >= 1 && id <= 114 && displayName.isNotEmpty())
                    artworkSelector.addItem(displayName, 68 + id);
            }
        }
    }
    artworkSelector.onChange = [this]
    {
        const int id = artworkSelector.getSelectedId();
        if (id < 69 || id > 182) return;
        processorRef.setUiSkinId(id);
        skinSelector.setSelectedId(0, juce::dontSendNotification);
        processorRef.setCustomSkinData({});
        customSkinImage = {};
        applySkin();
    };
    artworkSelector.setLookAndFeel(&materialLookAndFeel);
    addAndMakeVisible(artworkSelector);
    artworkSelector.setVisible(false);

    const int initialSkin = processorRef.getUiSkinId();
    if (initialSkin >= 29 && initialSkin <= 182)
        artworkSelector.setSelectedId(initialSkin, juce::dontSendNotification);
    else if (initialSkin >= 1 && initialSkin <= 10)
        skinSelector.setSelectedId(initialSkin, juce::dontSendNotification);
    else if (initialSkin >= 11 && initialSkin <= 28)
    {
        // Keep legacy procedural finishes intact for projects that saved them.
        skinSelector.setSelectedId(0, juce::dontSendNotification);
        artworkSelector.setSelectedId(0, juce::dontSendNotification);
    }
    else
    {
        processorRef.setUiSkinId(2);
        skinSelector.setSelectedId(2, juce::dontSendNotification);
    }

    skinGalleryButton.setButtonText("SKINS");
    skinGalleryButton.setTooltip("Browse 10 built-in finishes and the curated 114-skin photo library");
    skinGalleryButton.onClick = [this]
    {
        if (skinGallery != nullptr)
        {
            skinGallery->refresh();
            skinGallery->setVisible(true);
            skinGallery->toFront(true);
        }
    };
    skinGalleryButton.setLookAndFeel(&materialLookAndFeel);
    addAndMakeVisible(skinGalleryButton);
    importSkinButton.setButtonText("LOAD PHOTO");
    importSkinButton.setTooltip("Load a JPG or PNG photo from any folder on this computer");
    importSkinButton.setLookAndFeel(&materialLookAndFeel);
    importSkinButton.onClick = [this] { chooseCustomSkinPhoto(); };
    addAndMakeVisible(importSkinButton);

    skinGallery = std::make_unique<SkinGalleryComponent>();
    skinGallery->onApplyFactory = [this](int skinId)
    {
        processorRef.setUiSkinId(skinId);
        if (skinId >= 1 && skinId <= 10)
        {
            skinSelector.setSelectedId(skinId, juce::dontSendNotification);
            artworkSelector.setSelectedId(0, juce::dontSendNotification);
        }
        else
        {
            artworkSelector.setSelectedId(skinId, juce::dontSendNotification);
            skinSelector.setSelectedId(0, juce::dontSendNotification);
        }
        processorRef.setCustomSkinData({});
        customSkinImage = {};

        applySkin();
    };
    addAndMakeVisible(*skinGallery);
    skinGallery->setVisible(false);

    scaleLabel.setText("SCALE", juce::dontSendNotification);
    scaleLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(scaleLabel);
    for (std::size_t i = 0; i < scaleButtons.size(); ++i)
    {
        auto& b = scaleButtons[i];
        b.setLookAndFeel(&materialLookAndFeel);
        b.setButtonText(juce::String(scaleValues[i]) + "%");
        b.setClickingTogglesState(true);
        b.setRadioGroupId(0x47424456);
        b.onClick = [this, i] { processorRef.setUiScalePercent(scaleValues[i]); applyUiScale(); };
        addAndMakeVisible(b);
    }

    categoryLabel.setText("ALL CATEGORIES", juce::dontSendNotification);
    categoryLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(categoryLabel);
    categoryKnob.setName("library-selector");
    categoryKnob.setLookAndFeel(&materialLookAndFeel);
    categoryKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    categoryKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    categoryKnob.setRange(0, juce::jmax(0, pedalboard.getLibraryNavigationCount() - 1), 1);
    categoryKnob.setValue(juce::jmax(0, pedalboard.getLibraryNavigationPosition()), juce::dontSendNotification);
    categoryKnob.setTooltip("Browse categories, ready effects and planned modules");
    categoryKnob.onValueChange = [this]
    {
        pedalboard.selectLibraryNavigationPosition(juce::roundToInt(categoryKnob.getValue()));
        refreshHardwareControls();
    };
    addAndMakeVisible(categoryKnob);
    categoryKnob.getProperties().set("knobStyle", processorRef.getKnobStyle(0));
    categoryKnob.onContextMenu = [this](GBDVKnobSlider& knob) { showKnobStyleMenu(knob); };

    chainLabel.setText("CHAIN SELECT", juce::dontSendNotification);
    chainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(chainLabel);
    chainKnob.setName("chain-selector");
    chainKnob.setLookAndFeel(&materialLookAndFeel);
    chainKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    chainKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    chainKnob.setRange(0, juce::jmax(0, pedalboard.getChainEffectCount() - 1), 1);
    chainKnob.setValue(juce::jmax(0, pedalboard.getChainEffectPosition()), juce::dontSendNotification);
    chainKnob.onValueChange = [this]
    {
        pedalboard.selectChainEffectPosition(juce::roundToInt(chainKnob.getValue()));
        refreshHardwareControls();
    };
    addAndMakeVisible(chainKnob);
    chainKnob.getProperties().set("knobStyle", processorRef.getKnobStyle(2));
    chainKnob.onContextMenu = [this](GBDVKnobSlider& knob) { showKnobStyleMenu(knob); };

    screenLabel.setText("SCREEN", juce::dontSendNotification);
    screenLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(screenLabel);
    screenKnob.setName("screen-page-selector");
    screenKnob.setLookAndFeel(&materialLookAndFeel);
    screenKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    screenKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    screenKnob.setRange(0, 5, 1);
    screenKnob.setValue(pedalboard.getDisplayPageIndex(), juce::dontSendNotification);
    screenKnob.setTooltip("Turn to switch the single display: Pedalboard, Library, Chain, Engine, VU and Spectrum");
    screenKnob.onValueChange = [this]
    {
        pedalboard.selectDisplayPage(juce::roundToInt(screenKnob.getValue()));
        refreshHardwareControls();
    };
    addAndMakeVisible(screenKnob);

    for (int i = 0; i < 9; ++i)
    {
        auto& label = encoderLabels[static_cast<std::size_t>(i)];
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
        label.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        label.setText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i)), juce::dontSendNotification);
        addAndMakeVisible(label);

        auto& knob = encoders[static_cast<std::size_t>(i)];
        knob.setLookAndFeel(&materialLookAndFeel);
        knob.setRange(0.0, 1.0, 0.0001);
        knob.setTextValueSuffix("");
        styleKnob(knob, juce::Colour(0xffff786e), juce::Colours::white);
        knob.getProperties().set("knobStyle", processorRef.getKnobStyle(i + 3));
        knob.onContextMenu = [this](GBDVKnobSlider& target) { showKnobStyleMenu(target); };
        addAndMakeVisible(knob);
    }

    // Ten independent wet/dry controls belong to physical chain positions.
    for (int i = 0; i < 10; ++i)
    {
        const auto index = static_cast<std::size_t>(i);
        auto& label = slotMixLabels[index];
        label.setText("S" + juce::String(i + 1) + " MIX", juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
        label.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        addAndMakeVisible(label);

        auto& slider = slotMixSliders[index];
        slider.setLookAndFeel(&materialLookAndFeel);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 18);
        slider.setNumDecimalPlacesToDisplay(0);
        slider.setRange(0.0, 100.0, 0.1);
        slider.setValue(100.0, juce::dontSendNotification);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffff786e));
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff55505a));
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff111318));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff7c4c59));
        slider.setTooltip("Independent dry/wet MIX for physical chain slot " + juce::String(i + 1));
        addAndMakeVisible(slider);
        slotMixAttachments[index] =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                processorRef.getParameterState(), "slotMix" + juce::String(i + 1), slider);

        auto& footswitch = slotFootswitches[index];
        footswitch.setName("slot-footswitch");
        footswitch.setButtonText(juce::String(i + 1));
        footswitch.setClickingTogglesState(false);
        footswitch.setTooltip("Enable or bypass chain slot " + juce::String(i + 1));
        footswitch.setLookAndFeel(&materialLookAndFeel);
        footswitch.onClick = [this, i]
        {
            processorRef.setSlotEnabled(i, !processorRef.isSlotEnabled(i));
            refreshHardwareControls();
        };
        addAndMakeVisible(footswitch);
    }

    auto configureHardwareKey = [this](juce::TextButton& button, const juce::String& tooltip)
    {
        button.setLookAndFeel(&materialLookAndFeel);
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38333e));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff8c3446));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5edf0));
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        button.setTooltip(tooltip);
        addAndMakeVisible(button);
    };
    configureHardwareKey(addFxButton, "Add the effect selected by the EFFECTS encoder in the selected category");
    configureHardwareKey(removeFxButton, "Delete the effect selected by CHAIN SELECT from the active chain");
    configureHardwareKey(moveLeftButton, "Move the selected effect one place earlier in the chain");
    configureHardwareKey(moveRightButton, "Move the selected effect one place later in the chain");
    configureHardwareKey(screenPreviousButton, "Show the previous main display page");
    configureHardwareKey(screenNextButton, "Show the next main display page");
    configureHardwareKey(aiStudioButton, "Open the embedded GBDV AI Studio workspace");
    aiStudioButton.setButtonText("AI STUDIO");
    aiStudioButton.onClick = [this] { setAIStudioMode(!aiStudioMode); };
    addFxButton.onClick = [this] { pedalboard.addSelectedLibraryEffect(); refreshHardwareControls(); };
    removeFxButton.onClick = [this] { pedalboard.removeSelectedEffectFromChain(); refreshHardwareControls(); };
    moveLeftButton.onClick = [this] { pedalboard.moveSelectedEffectFromHardware(-1); refreshHardwareControls(); };
    moveRightButton.onClick = [this] { pedalboard.moveSelectedEffectFromHardware(1); refreshHardwareControls(); };
    screenPreviousButton.onClick = [this] { pedalboard.stepDisplayPage(-1); };
    screenNextButton.onClick = [this] { pedalboard.stepDisplayPage(1); };

    masterSwitch.setName("master-footswitch");
    masterSwitch.setButtonText(juce::String());
    masterSwitch.setClickingTogglesState(true);
    masterSwitch.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    masterSwitch.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    masterSwitch.setTooltip("Master pedalboard footswitch: global power and transparent audio bypass");
    masterSwitch.setLookAndFeel(&materialLookAndFeel);
    addAndMakeVisible(masterSwitch);
    masterPowerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.getParameterState(), "masterEnabled", masterSwitch);
    parameterPageButton.setLookAndFeel(&materialLookAndFeel);
    parameterPageButton.onClick = [this]
    {
        const int pageCount = juce::jmax(1, (pedalboard.getSelectedParameterCount() + 8) / 9);
        if (pageCount > 1)
        {
            parameterPage = (parameterPage + 1) % pageCount;
            refreshHardwareControls();
        }
    };
    addAndMakeVisible(parameterPageButton);

    statusLabel.setText("MASTER POWER  /  ACTIVE", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(statusLabel);

    setResizable(false, false);
    setAIStudioMode(false);
    applyUiScale();
    applySkin();
    refreshHardwareControls();
    refreshPowerState();
    startTimerHz(12);
}

UniversalFXEngineAudioProcessorEditor::~UniversalFXEngineAudioProcessorEditor()
{
    stopTimer();
    skinFileChooser.reset();
    removeMouseListener(&scaleContextListener);
    for (auto& knob : encoders) knob.setLookAndFeel(nullptr);
    for (auto& slider : slotMixSliders) slider.setLookAndFeel(nullptr);
    for (auto& footswitch : slotFootswitches) footswitch.setLookAndFeel(nullptr);
    importSkinButton.setLookAndFeel(nullptr);
    skinGalleryButton.setLookAndFeel(nullptr);
    aiStudioButton.setLookAndFeel(nullptr);
    for (auto& button : scaleButtons) button.setLookAndFeel(nullptr);
    parameterPageButton.setLookAndFeel(nullptr);
    for (auto* combo : { &modeSelector, &skinSelector, &artworkSelector }) combo->setLookAndFeel(nullptr);
    categoryKnob.setLookAndFeel(nullptr);
    chainKnob.setLookAndFeel(nullptr);
    screenKnob.setLookAndFeel(nullptr);
    for (auto* button : { &addFxButton, &removeFxButton, &moveLeftButton, &moveRightButton,
                          &screenPreviousButton, &screenNextButton, &masterSwitch, &skinGalleryButton })
        button->setLookAndFeel(nullptr);
}



void UniversalFXEngineAudioProcessorEditor::showScaleContextMenu(const juce::MouseEvent& event)
{
    juce::PopupMenu menu;
    menu.addSectionHeader("OLED DISPLAY");
    menu.addItem(100, "SHOW OLED FRAME", true, processorRef.isOledFrameVisible());
    menu.addSeparator();
    menu.addSectionHeader("INTERFACE SCALE");
    const int currentScale = processorRef.getUiScalePercent();
    for (std::size_t i = 0; i < scaleValues.size(); ++i)
        menu.addItem(static_cast<int>(i) + 1,
                     juce::String(scaleValues[i]) + "%",
                     true, scaleValues[i] == currentScale);

    juce::Component::SafePointer<UniversalFXEngineAudioProcessorEditor> safeEditor(this);
    auto* target = event.originalComponent != nullptr
        ? event.originalComponent : static_cast<juce::Component*>(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target),
        [safeEditor](int result)
        {
            if (safeEditor == nullptr || result == 0)
                return;
            if (result == 100)
            {
                safeEditor->processorRef.setOledFrameVisible(
                    !safeEditor->processorRef.isOledFrameVisible());
                safeEditor->repaint();
                return;
            }
            if (result < 1 || result > static_cast<int>(scaleValues.size()))
                return;
            safeEditor->processorRef.setUiScalePercent(
                scaleValues[static_cast<std::size_t>(result - 1)]);
            safeEditor->applyUiScale();
        });
}

void UniversalFXEngineAudioProcessorEditor::showKnobStyleMenu(GBDVKnobSlider& knob)
{
    static constexpr std::array<const char*, 14> names {{
        "KNURLED STEEL", "ANODISED METAL TOP", "CHICKEN HEAD", "SCULPTED OBSIDIAN",
        "PEDAL GRIP", "DOME", "UFO", "RINGO", "BELL", "PRECISION ALUMINIUM",
        "LED ENCODER", "SKIRTED METAL", "ILLUMINATED ENCODER", "HEAVY KNURL"
    }};
    const int knobIndex = getKnobStyleIndex(knob);
    if (knobIndex < 0) return;

    juce::PopupMenu menu;
    menu.addSectionHeader("KNOB FINISH");
    const int current = processorRef.getKnobStyle(knobIndex);
    for (int i=0;i<static_cast<int>(names.size());++i)
        menu.addItem(i+1,names[static_cast<std::size_t>(i)],true,current==i);
    menu.addSeparator();
    menu.addItem(100,"APPLY THIS FINISH TO ALL KNOBS");

    juce::Component::SafePointer<UniversalFXEngineAudioProcessorEditor> safeEditor(this);
    juce::Component::SafePointer<GBDVKnobSlider> safeKnob(&knob);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&knob),
        [safeEditor,safeKnob](int result)
        {
            if(safeEditor==nullptr||safeKnob==nullptr||result<=0)return;
            if(result==100){const int index=safeEditor->getKnobStyleIndex(*safeKnob);
                if(index>=0)safeEditor->applyKnobStyleToAll(safeEditor->processorRef.getKnobStyle(index));
                return;}
            if(result<=14)safeEditor->applyKnobStyle(*safeKnob,result-1);
        });
}

int UniversalFXEngineAudioProcessorEditor::getKnobStyleIndex(const GBDVKnobSlider& knob) const noexcept
{
    if(&knob==&categoryKnob)return 0;
    if(&knob==&chainKnob)return 2;
    for(std::size_t i=0;i<encoders.size();++i)
        if(&knob==&encoders[i])return static_cast<int>(i)+3;
    return -1;
}

void UniversalFXEngineAudioProcessorEditor::applyKnobStyle(GBDVKnobSlider& knob,int styleIndex)
{
    const int index=getKnobStyleIndex(knob);
    if(index<0)return;
    const int safeStyle=juce::jlimit(0,13,styleIndex);
    processorRef.setKnobStyle(index,safeStyle);
    knob.getProperties().set("knobStyle",safeStyle);
    knob.repaint();
}

void UniversalFXEngineAudioProcessorEditor::applyKnobStyleToAll(int styleIndex)
{
    const int safeStyle=juce::jlimit(0,13,styleIndex);
    for (const auto& entry : { std::pair<GBDVKnobSlider*, int>{ &categoryKnob, 0 },
                                std::pair<GBDVKnobSlider*, int>{ &chainKnob, 2 } })
    {
        processorRef.setKnobStyle(entry.second, safeStyle);
        entry.first->getProperties().set("knobStyle", safeStyle);
        entry.first->repaint();
    }
    for(std::size_t i=0;i<encoders.size();++i){
        const int index=static_cast<int>(i)+3;
        processorRef.setKnobStyle(index,safeStyle);
        encoders[i].getProperties().set("knobStyle",safeStyle);
        encoders[i].repaint();
    }
}

void UniversalFXEngineAudioProcessorEditor::refreshHardwareControls()
{
    const int selected = pedalboard.getSelectedEffectIndex();
    if (selected != lastSelectedEffect)
    {
        lastSelectedEffect = selected;
        parameterPage = 0;
    }

    const int parameterCount = pedalboard.getSelectedParameterCount();
    const int pageCount = juce::jmax(1, (parameterCount + 8) / 9);
    parameterPage = juce::jlimit(0, pageCount - 1, parameterPage);
    parameterPageButton.setVisible(pageCount > 1);
    screenKnob.setValue(pedalboard.getDisplayPageIndex(), juce::dontSendNotification);
    parameterPageButton.setButtonText("PARAMS " + juce::String(parameterPage + 1)
                                      + "/" + juce::String(pageCount));

    const int libraryCount = pedalboard.getLibraryNavigationCount();
    const int chainCount = pedalboard.getChainEffectCount();
    const int lastLibraryPosition = juce::jmax(0, libraryCount - 1);
    const int safeLibraryPosition = libraryCount > 0
        ? juce::jlimit(0, lastLibraryPosition, pedalboard.getLibraryNavigationPosition()) : 0;

    categoryLabel.setText("ALL CATEGORIES", juce::dontSendNotification);
    categoryKnob.setEnabled(libraryCount > 1);
    categoryKnob.setTooltip(libraryCount > 0
        ? "Browse category headings, available effects and planned modules"
        : "The effect library is empty");
    if (categoryKnob.getMinimum() != 0.0
        || categoryKnob.getMaximum() != static_cast<double>(lastLibraryPosition))
        categoryKnob.setRange(0.0, static_cast<double>(lastLibraryPosition), 1.0);
    if (std::abs(categoryKnob.getValue() - static_cast<double>(safeLibraryPosition)) > 0.001)
        categoryKnob.setValue(static_cast<double>(safeLibraryPosition), juce::dontSendNotification);

    const int chainPosition = pedalboard.getChainEffectPosition();
    const int safeChainPosition = chainCount > 0
        ? juce::jlimit(0, chainCount - 1, chainPosition < 0 ? 0 : chainPosition) : 0;
    chainKnob.setEnabled(chainCount > 0);
    chainKnob.setTooltip(chainCount > 0
        ? "Select an effect already inserted in the signal chain"
        : "The active effect chain is empty");
    chainLabel.setText(chainCount > 0
        ? "CHAIN SELECT  /  " + pedalboard.getSelectedEffectName()
        : "CHAIN SELECT  /  EMPTY", juce::dontSendNotification);
    if (chainKnob.getMinimum() != 0.0
        || chainKnob.getMaximum() != static_cast<double>(juce::jmax(0, chainCount - 1)))
        chainKnob.setRange(0.0, static_cast<double>(juce::jmax(0, chainCount - 1)), 1.0);
    if (std::abs(chainKnob.getValue() - static_cast<double>(safeChainPosition)) > 0.001)
        chainKnob.setValue(static_cast<double>(safeChainPosition), juce::dontSendNotification);

    const auto effectOrder = processorRef.getEffectOrder();
    int selectedChainPosition = -1;
    int activeChainCount = 0;
    for (const int effect : effectOrder)
    {
        if (!processorRef.isEffectInChain(effect)) continue;
        if (effect == selected) selectedChainPosition = activeChainCount;
        ++activeChainCount;
    }
    const int libraryEffect = pedalboard.getLibraryNavigationEffectIndex();
    addFxButton.setEnabled(libraryEffect >= 0 && !processorRef.isEffectInChain(libraryEffect));
    removeFxButton.setEnabled(selectedChainPosition >= 0);
    moveLeftButton.setEnabled(selectedChainPosition > 0);
    moveRightButton.setEnabled(selectedChainPosition >= 0
        && selectedChainPosition + 1 < activeChainCount);

    static const juce::StringArray slotNames {
        "OD", "FUZZ", "CHO", "CLIP", "PHA", "RING", "FLG",
        "TRM", "VIB", "DLY", "CAB", "EQ", "CMP"
    };
    const auto physicalOrder = processorRef.getEffectOrder();
    for (int i = 0; i < 10; ++i)
    {
        const int effect = physicalOrder[static_cast<std::size_t>(i)];
        const bool occupied = processorRef.isEffectInChain(effect);
        const auto slot = static_cast<std::size_t>(i);
        slotMixSliders[slot].setEnabled(occupied);
        slotMixLabels[slot].setText(occupied
            ? slotNames[juce::jlimit(0, slotNames.size() - 1, effect)] + " MIX"
            : "EMPTY SLOT", juce::dontSendNotification);

        auto& footswitch = slotFootswitches[slot];
        footswitch.setEnabled(occupied);
        footswitch.setToggleState(occupied && processorRef.isSlotEnabled(i),
                                  juce::dontSendNotification);
        footswitch.setButtonText(juce::String(i + 1));
        footswitch.setTooltip(occupied
            ? "Slot " + juce::String(i + 1) + " / " + slotNames[juce::jlimit(0, slotNames.size() - 1, effect)]
                + " — enable or bypass this effect"
            : "Empty slot — add an effect from the library");
    }

    for (int i = 0; i < 9; ++i)
    {
        const auto slot = static_cast<std::size_t>(i);
        const auto parameterId = pedalboard.getSelectedParameterId(i, parameterPage);
        auto& label = encoderLabels[slot];
        auto& knob = encoders[slot];
        label.setText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))
                      + "  " + pedalboard.getSelectedParameterName(i, parameterPage),
                      juce::dontSendNotification);

        if (mappedParameterIds[slot] != parameterId)
        {
            // Detach the old parameter before binding the new module/page.
            // SliderAttachment also supplies correct host gestures and native
            // engineering-unit text conversion for typed values.
            encoderAttachments[slot].reset();
            mappedParameterIds[slot] = parameterId;
            if (parameterId.isNotEmpty()
                && processorRef.getParameterState().getParameter(parameterId) != nullptr)
            {
                encoderAttachments[slot] =
                    std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                        processorRef.getParameterState(), parameterId, knob);
            }
        }

        const bool available = encoderAttachments[slot] != nullptr;
        if (knob.isEnabled() != available)
            knob.setEnabled(available);
        if (!available)
        {
            knob.setRange(0.0, 1.0, 0.001);
            knob.textFromValueFunction = [](double) { return juce::String(); };
            knob.valueFromTextFunction = [](const juce::String&) { return 0.0; };
            knob.setValue(0.0, juce::dontSendNotification);
        }
    }
}

void UniversalFXEngineAudioProcessorEditor::chooseCustomSkinPhoto()
{
    if (skinFileChooser != nullptr) return;
    skinFileChooser = std::make_unique<juce::FileChooser>(
        "Choose a custom GBDV photo skin", juce::File{}, "*.jpg;*.jpeg;*.png");
    skinFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                juce::MemoryBlock bytes;
                const auto fileSize = file.getSize();
                if (fileSize > 0
                    && static_cast<std::uint64_t>(fileSize) <= SkinImageSafety::maxFileBytes
                    && file.loadFileAsData(bytes)
                    && SkinImageSafety::isSafeData(bytes.getData(), bytes.getSize()))
                {
                    auto image = SkinImageSafety::loadFromData(bytes.getData(), bytes.getSize());
                    if (image.isValid())
                    {
                        const auto encoded = bytes.toBase64Encoding();
                        if (encoded.length() <= 7 * 1024 * 1024)
                        {
                            processorRef.setCustomSkinData(encoded);
                            customSkinImage = image;
                            applySkin();
                            statusLabel.setText("CUSTOM PHOTO SKIN  /  LOADED", juce::dontSendNotification);
                        }
                    }
                }
            }
            skinFileChooser.reset();
        });
}

void UniversalFXEngineAudioProcessorEditor::applyUiScale()
{
    const int scale = processorRef.getUiScalePercent();
    scaleFactor = static_cast<float>(scale) / 100.0f;
    materialLookAndFeel.setUiScale(scaleFactor);
    for (std::size_t i = 0; i < scaleButtons.size(); ++i)
        scaleButtons[i].setToggleState(scaleValues[i] == scale, juce::dontSendNotification);
    setSize(juce::roundToInt(baseWidth * scaleFactor), juce::roundToInt(baseHeight * scaleFactor));
    resized();
    applySkin();
}

void UniversalFXEngineAudioProcessorEditor::applySkin()
{
    const int skin = processorRef.getUiSkinId();
    if (!customSkinImage.isValid())
    {
        const auto saved = processorRef.getCustomSkinData();
        if (saved.isNotEmpty())
        {
            juce::MemoryBlock decoded;
            if (decoded.fromBase64Encoding(saved)
                && decoded.getSize() <= SkinImageSafety::maxFileBytes)
                customSkinImage = SkinImageSafety::loadFromData(decoded.getData(), decoded.getSize());
        }
    }
    const auto accent = customSkinImage.isValid()
        ? accentFromImage(customSkinImage) : accentFor(skin, animationPhase);
    materialLookAndFeel.setAccentOverride(accent);
    pedalboard.setAccentOverride(accent);
    if (skinGallery != nullptr)
        skinGallery->setAccentOverride(accent);
    // Every label follows the active skin's sampled neon accent. Light
    // chassis finishes use a darker version of the same hue for contrast.
    const auto text = skinLabelColour(accent, backgroundFor(skin));
    materialLookAndFeel.setMaterial(skin, animationPhase);
    titleLabel.setColour(juce::Label::textColourId, text);
    titleLabel.setFont(juce::Font(juce::FontOptions(juce::jmax(12.0f, 24.0f * scaleFactor)).withStyle("Bold")));
    for (auto* label : { &modeLabel, &skinLabel, &artworkLabel, &scaleLabel, &chainLabel, &categoryLabel })
    {
        label->setColour(juce::Label::textColourId, text.withAlpha(0.94f));
        label->setFont(juce::Font(juce::FontOptions(juce::jmax(10.5f, 14.0f * scaleFactor)).withStyle("Bold")));
    }
    for (auto* combo : { &modeSelector, &skinSelector, &artworkSelector })
    {
        combo->setColour(juce::ComboBox::backgroundColourId, panelFor(skin));
        combo->setColour(juce::ComboBox::textColourId, text);
        combo->setColour(juce::ComboBox::outlineColourId, accent);
        combo->setColour(juce::ComboBox::arrowColourId, accent);
    }
    skinGalleryButton.setColour(juce::TextButton::buttonColourId, panelFor(skin));
    skinGalleryButton.setColour(juce::TextButton::textColourOffId, text);
    skinGalleryButton.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.55f));
    importSkinButton.setColour(juce::TextButton::buttonColourId, panelFor(skin).brighter(0.12f));
    importSkinButton.setColour(juce::TextButton::textColourOffId, text);
    importSkinButton.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.58f));
    for (auto& b : scaleButtons)
    {
        b.setColour(juce::TextButton::buttonColourId, panelFor(skin));
        b.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.65f));
        b.setColour(juce::TextButton::textColourOffId, text.withAlpha(0.82f));
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
    for (auto* b : { &addFxButton, &removeFxButton, &moveLeftButton, &moveRightButton,
                     &screenPreviousButton, &screenNextButton })
    {
        b->setColour(juce::TextButton::buttonColourId, panelFor(skin).brighter(0.10f));
        b->setColour(juce::TextButton::textColourOffId, text);
        b->setColour(juce::TextButton::textColourOnId, text);
        b->setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.48f));
    }
    for (auto* b : { &masterSwitch, &parameterPageButton, &aiStudioButton })
    {
        b->setColour(juce::TextButton::buttonColourId, panelFor(skin));
        b->setColour(juce::TextButton::textColourOffId, text);
        b->setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.55f));
    }
    statusLabel.setColour(juce::Label::textColourId, text.withAlpha(0.88f));
    statusLabel.setFont(juce::Font(juce::FontOptions(juce::jmax(10.5f, 14.0f * scaleFactor)).withStyle("Bold")));
    for (auto& knob : encoders) styleKnob(knob, accent, text);
    for (auto& label : encoderLabels)
    {
        label.setColour(juce::Label::textColourId, text.withAlpha(0.96f));
        label.setFont(juce::Font(juce::FontOptions(juce::jmax(10.5f, 13.5f * scaleFactor)).withStyle("Bold")));
    }
    for (auto& label : slotMixLabels)
    {
        label.setColour(juce::Label::textColourId, text.withAlpha(0.96f));
        label.setFont(juce::Font(juce::FontOptions(juce::jmax(11.0f, 15.0f * scaleFactor)).withStyle("Bold")));
    }
    for (auto& slider : slotMixSliders)
    {
        slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, accent.withAlpha(0.34f));
        slider.setColour(juce::Slider::thumbColourId, text);
        slider.setColour(juce::Slider::textBoxTextColourId, text);
        slider.setColour(juce::Slider::textBoxOutlineColourId, accent.withAlpha(0.55f));
    }
    for (auto& footswitch : slotFootswitches)
    {
        footswitch.setColour(juce::TextButton::buttonColourId, panelFor(skin));
        footswitch.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.42f));
        footswitch.setColour(juce::TextButton::textColourOffId, text);
        footswitch.setColour(juce::TextButton::textColourOnId, text);
    }
    chainKnob.setColour(juce::Slider::rotarySliderFillColourId, accent.brighter(0.12f));
    chainKnob.setColour(juce::Slider::rotarySliderOutlineColourId, accent.withAlpha(0.35f));
    screenKnob.setColour(juce::Slider::rotarySliderFillColourId, accent.brighter(0.20f));
    screenKnob.setColour(juce::Slider::rotarySliderOutlineColourId, accent.withAlpha(0.48f));
    screenLabel.setColour(juce::Label::textColourId, text.withAlpha(0.88f));
    screenLabel.setFont(juce::Font(juce::FontOptions(juce::jmax(10.0f, 12.5f * scaleFactor)).withStyle("Bold")));
    categoryKnob.setColour(juce::Slider::rotarySliderFillColourId, accent.withAlpha(0.82f));
    categoryKnob.setColour(juce::Slider::rotarySliderOutlineColourId, accent.withAlpha(0.28f));
    repaint();
    if (skin == 3 || skin == 4) startTimerHz(30);
}

void UniversalFXEngineAudioProcessorEditor::timerCallback()
{
    animationPhase += 0.022f;
    if (animationPhase > 6.2831853f) animationPhase -= 6.2831853f;
    materialLookAndFeel.setMaterial(processorRef.getUiSkinId(), animationPhase);
    pedalboard.updateMeterTelemetry(processorRef.consumeOutputPeakLeft(),
                                    processorRef.consumeOutputPeakRight());
    pedalboard.updateSpectrumTelemetry();
    refreshHardwareControls();
    refreshPowerState();
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::refreshPowerState()
{
    const auto* enabled = processorRef.getParameterState().getRawParameterValue("masterEnabled");
    const bool powered = enabled == nullptr || enabled->load(std::memory_order_relaxed) >= 0.5f;
    if (powered == lastPowerState) return;
    lastPowerState = powered;

    // Master bypass dims the display and its pilot lighting; it must not remove
    // the user's controls or make the active chain impossible to edit.
    pedalboard.setVisible(true);
    pedalboard.setEnabled(true);
    pedalboard.setAlpha(powered ? 1.0f : 0.42f);

    for (auto* component : { static_cast<juce::Component*>(&skinLabel),
                             static_cast<juce::Component*>(&skinSelector),
                             static_cast<juce::Component*>(&artworkLabel),
                             static_cast<juce::Component*>(&artworkSelector),
                             static_cast<juce::Component*>(&skinGalleryButton),
                             static_cast<juce::Component*>(&scaleLabel),
                             static_cast<juce::Component*>(&categoryLabel),
                             static_cast<juce::Component*>(&categoryKnob),
                             static_cast<juce::Component*>(&chainLabel),
                             static_cast<juce::Component*>(&chainKnob),
                             static_cast<juce::Component*>(&screenLabel),
                             static_cast<juce::Component*>(&screenKnob),
                             static_cast<juce::Component*>(&statusLabel),
                             static_cast<juce::Component*>(&addFxButton),
                             static_cast<juce::Component*>(&removeFxButton),
                             static_cast<juce::Component*>(&moveLeftButton),
                             static_cast<juce::Component*>(&moveRightButton),
                             static_cast<juce::Component*>(&screenPreviousButton),
                             static_cast<juce::Component*>(&screenNextButton) })
        component->setVisible(true);

    if (!powered && skinGallery != nullptr)
        skinGallery->setVisible(false);

    for (auto& button : scaleButtons) button.setVisible(true);
    for (auto& label : encoderLabels) label.setVisible(true);
    for (auto& knob : encoders) knob.setVisible(true);
    for (auto& footswitch : slotFootswitches) footswitch.setVisible(true);
    masterSwitch.setVisible(true);
    statusLabel.setText(powered ? "MASTER POWER  /  ACTIVE" : "MASTER POWER  /  BYPASS",
                        juce::dontSendNotification);
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& g)
{
    const int skin = processorRef.getUiSkinId();
    const auto* master = processorRef.getParameterState().getRawParameterValue("masterEnabled");
    const bool powered = master == nullptr || master->load(std::memory_order_relaxed) >= 0.5f;
    const auto bg = powered ? backgroundFor(skin) : juce::Colour(0xff030305);
    const auto panel = powered ? panelFor(skin) : juce::Colour(0xff09090c);
    const auto accent = powered ? accentFor(skin, animationPhase) : juce::Colour(0xff29272d);
    g.fillAll(bg);
    auto outer = getLocalBounds().toFloat().reduced(12.0f * scaleFactor);
    g.setGradientFill(juce::ColourGradient(panel.brighter(0.16f), outer.getTopLeft(),
                                           bg.darker(0.35f), outer.getBottomRight(), false));
    g.fillRoundedRectangle(outer, 22.0f * scaleFactor);
    // Factory and user artwork are full chassis finishes, not small decals.
    // The parent paints this surface first; JUCE then paints the display,
    // rotary controls, buttons, switches and labels as child components above it.
    const bool factoryArtworkSelected = (skin >= 29 && skin <= 68) || (skin >= 69 && skin <= 182);
    const auto factoryArtwork = factoryArtworkSelected ? artistStickerForSkin(skin) : juce::Image{};
    const juce::Image* surfaceArtwork = customSkinImage.isValid() ? &customSkinImage
        : (factoryArtwork.isValid() ? &factoryArtwork : nullptr);

    if (surfaceArtwork != nullptr && surfaceArtwork->isValid())
    {
        const auto surfaceBounds = outer.reduced(5.0f * scaleFactor);
        juce::Graphics::ScopedSaveState artworkState(g);
        juce::Path chassisClip;
        chassisClip.addRoundedRectangle(surfaceBounds, 18.0f * scaleFactor);
        g.reduceClipRegion(chassisClip);
        // Fill the complete chassis width with a restrained full-bleed backdrop,
        // then draw the original artwork above it with its aspect ratio preserved.
        // This fills side gaps without stretching or cropping the readable artwork.
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(0.34f);
        g.drawImageWithin(*surfaceArtwork,
            juce::roundToInt(surfaceBounds.getX()),
            juce::roundToInt(surfaceBounds.getY()),
            juce::roundToInt(surfaceBounds.getWidth()),
            juce::roundToInt(surfaceBounds.getHeight()),
            juce::RectanglePlacement::fillDestination, false);
        g.setOpacity(1.0f);

        const auto destination = surfaceBounds.toNearestInt();
        g.drawImageWithin(*surfaceArtwork,
            destination.getX(), destination.getY(),
            destination.getWidth(), destination.getHeight(),
            juce::RectanglePlacement::centred, false);
    }
    else
    {
        drawSkinSurface(g, outer.reduced(5.0f * scaleFactor), skin, accent, animationPhase);
    }

    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(outer.reduced(3.0f * scaleFactor), 19.0f * scaleFactor, 5.0f * scaleFactor);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawRoundedRectangle(outer.reduced(2.0f * scaleFactor), 20.0f * scaleFactor, 1.0f * scaleFactor);
    g.setColour(accent.withAlpha(0.78f));
    g.drawRoundedRectangle(outer, 22.0f * scaleFactor, 1.4f * scaleFactor);
    // Four recessed chassis fasteners make the enclosure read as a physical unit.
    for (const auto point : { outer.getTopLeft().translated(17.0f, 17.0f),
                              outer.getTopRight().translated(-17.0f, 17.0f),
                              outer.getBottomLeft().translated(17.0f, -17.0f),
                              outer.getBottomRight().translated(-17.0f, -17.0f) })
    {
        g.setColour(juce::Colours::black.withAlpha(0.52f));
        g.fillEllipse(point.x - 4.0f, point.y - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.28f));
        g.drawLine(point.x - 2.0f, point.y - 1.5f, point.x + 2.0f, point.y + 1.5f, 0.8f);
    }

    if (processorRef.isOledFrameVisible())
    {
        auto display = pedalboard.getBounds().toFloat().expanded(7.0f * scaleFactor);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillRoundedRectangle(display.expanded(5.0f * scaleFactor), 17.0f * scaleFactor);
        g.setColour(accent.withAlpha(0.08f));
        g.fillRoundedRectangle(display.expanded(9.0f * scaleFactor), 20.0f * scaleFactor);
        g.setColour(accent.withAlpha(0.32f));
        g.drawRoundedRectangle(display.expanded(5.0f * scaleFactor), 17.0f * scaleFactor, 2.0f * scaleFactor);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawLine(display.getX() + 14.0f, display.getY() + 2.0f,
                   display.getRight() - 14.0f, display.getY() + 2.0f, 1.0f);
    }

    // Recessed hardware-control deck and engraved legends.
    auto deck = juce::Rectangle<float>(outer.getX() + 28.0f * scaleFactor,
        outer.getBottom() - 164.0f * scaleFactor, outer.getWidth() - 56.0f * scaleFactor,
        126.0f * scaleFactor);
    g.setColour(juce::Colours::black.withAlpha(0.26f));
    g.fillRoundedRectangle(deck, 13.0f * scaleFactor);
    g.setColour(accent.withAlpha(0.18f));
    g.drawRoundedRectangle(deck, 13.0f * scaleFactor, 1.0f * scaleFactor);
    g.setColour(skinLabelColour(accent, bg).withAlpha(0.96f));
    g.setFont(juce::Font(juce::FontOptions(juce::jmax(11.5f, 14.5f * scaleFactor)).withStyle("Bold")));
    auto selectorHeadingBounds = categoryLabel.getBounds();
    selectorHeadingBounds.setRight(chainLabel.getBounds().getRight());
    selectorHeadingBounds.setY(selectorHeadingBounds.getY() - 13);
    g.drawText("LIBRARY  /  ACTIVE CHAIN",
               selectorHeadingBounds, juce::Justification::centred, false);
    g.drawText("CHASSIS CONTROL  /  SIGNAL ROUTING", deck.removeFromRight(350.0f * scaleFactor),
               juce::Justification::centred, false);

    if (!powered)
    {
        auto darkScreen = pedalboard.getBounds().toFloat().expanded(7.0f * scaleFactor);
        g.setColour(juce::Colour(0xff010102).withAlpha(0.98f));
        g.fillRoundedRectangle(darkScreen, 16.0f * scaleFactor);
        g.setColour(juce::Colour(0xff77717b));
        g.setFont(juce::Font(juce::FontOptions(15.0f * scaleFactor).withStyle("Bold")));
        g.drawText("POWER OFF  /  PRESS SWITCH", darkScreen.toNearestInt(),
                   juce::Justification::centred, false);
    }
}


void UniversalFXEngineAudioProcessorEditor::setAIStudioMode(bool shouldShow)
{
    aiStudioMode = shouldShow;
    aiStudio.setVisible(shouldShow);
    pedalboard.setVisible(!shouldShow);

    // Keep pedalboard-only skin controls out of the AI workspace.
    skinGalleryButton.setVisible(!shouldShow);
    importSkinButton.setVisible(!shouldShow);

    for (auto* component : {
        static_cast<juce::Component*>(&scaleLabel),
        static_cast<juce::Component*>(&categoryLabel),
        static_cast<juce::Component*>(&categoryKnob),
        static_cast<juce::Component*>(&chainLabel),
        static_cast<juce::Component*>(&chainKnob),
        static_cast<juce::Component*>(&screenLabel),
        static_cast<juce::Component*>(&screenKnob),
        static_cast<juce::Component*>(&addFxButton),
        static_cast<juce::Component*>(&removeFxButton),
        static_cast<juce::Component*>(&moveLeftButton),
        static_cast<juce::Component*>(&moveRightButton),
        static_cast<juce::Component*>(&screenPreviousButton),
        static_cast<juce::Component*>(&screenNextButton),
        static_cast<juce::Component*>(&parameterPageButton),
        static_cast<juce::Component*>(&statusLabel)
    })
        component->setVisible(!shouldShow);

    for (auto& button : scaleButtons) button.setVisible(!shouldShow);
    for (auto& label : encoderLabels) label.setVisible(!shouldShow);
    for (auto& knob : encoders) knob.setVisible(!shouldShow);
    for (auto& slider : slotMixSliders) slider.setVisible(!shouldShow);
    for (auto& label : slotMixLabels) label.setVisible(!shouldShow);
    for (auto& button : slotFootswitches) button.setVisible(!shouldShow);

    if (shouldShow && skinGallery != nullptr)
        skinGallery->setVisible(false);

    aiStudioButton.setButtonText(shouldShow ? "BACK TO PEDALS" : "AI STUDIO");
    aiStudioButton.setToggleState(shouldShow, juce::dontSendNotification);
    if (shouldShow)
        aiStudio.toFront(false);
    masterSwitch.toFront(false);
    aiStudioButton.toFront(false);
    resized();
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    // The editor background itself also opens the scale menu. Child controls
    // are handled by the shared mouse listener; rotary knobs keep their menus.
    if (event.mods.isPopupMenu())
        showScaleContextMenu(event);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    const float s = juce::jlimit(0.5f, 1.0f, scaleFactor);
    const auto px = [s](float value) { return juce::roundToInt(value * s); };
    auto area = getLocalBounds().reduced(px(28), px(16));
    auto header = area.removeFromTop(px(54));

    titleLabel.setBounds(header.removeFromLeft(px(250)));
    masterSwitch.setBounds(header.removeFromRight(px(76)).withSizeKeepingCentre(px(70), px(50)));
    aiStudioButton.setBounds(header.removeFromRight(px(112)).reduced(px(2)));

    // One visible SKINS entry opens the unified preset and artwork browser.
    skinGalleryButton.setBounds(header.removeFromRight(px(92)).reduced(px(2)));
    importSkinButton.setBounds(header.removeFromRight(px(124)).reduced(px(2)));
    auto screenControl = header.removeFromRight(px(64));
    screenLabel.setBounds(screenControl.removeFromTop(px(15)));
    screenKnob.setBounds(screenControl.withSizeKeepingCentre(px(44), px(44)));
    modeSelector.setBounds({});
    modeLabel.setBounds({});

    auto scaleRow = area.removeFromTop(px(25));
    scaleLabel.setBounds(scaleRow.removeFromLeft(px(52)));
    for (auto& button : scaleButtons)
        button.setBounds(scaleRow.removeFromLeft(px(42)).reduced(px(1)));

    area.removeFromTop(px(7));
    // One shared content width keeps the OLED, hardware deck and ten slot
    // controls on the same vertical guides at every supported UI scale.
    const int contentWidth = juce::jmax(px(1), juce::jmin(area.getWidth(), px(900)));
    aiStudio.setBounds(area);
    auto screenArea = area.removeFromTop(px(320));
    screenArea = screenArea.withSizeKeepingCentre(contentWidth, screenArea.getHeight());
    pedalboard.setBounds(screenArea);

    area.removeFromTop(px(5));
    auto hardware = area.removeFromTop(px(176)).reduced(px(4), 0);
    hardware = hardware.withSizeKeepingCentre(contentWidth, hardware.getHeight());
    const auto hardwareBounds = hardware;
    const int cellWidth = hardware.getWidth() / 11;
    const int labelHeight = px(19);
    const int knobSize = px(58);
    const int selectorKnobSize = px(66);
    const int groupTop = hardware.getY();
    const int commonKnobCentreY = groupTop + labelHeight + selectorKnobSize / 2;

    for (int i = 0; i < 11; ++i)
    {
        auto col = (i == 10) ? hardware : hardware.removeFromLeft(cellWidth);
        const auto labelBounds = col.removeFromTop(labelHeight);

        if (i == 0)
        {
            categoryLabel.setBounds(labelBounds);
            categoryKnob.setBounds(juce::Rectangle<int>(0, 0, selectorKnobSize, selectorKnobSize)
                .withCentre(juce::Point<int>(col.getCentreX(), commonKnobCentreY)));
        }
        else if (i == 1)
        {
            chainLabel.setBounds(labelBounds);
            chainKnob.setBounds(juce::Rectangle<int>(0, 0, selectorKnobSize, selectorKnobSize)
                .withCentre(juce::Point<int>(col.getCentreX(), commonKnobCentreY)));
        }
        else
        {
            const auto slot = static_cast<std::size_t>(i - 2);
            encoderLabels[slot].setBounds(labelBounds);
            auto knobBounds = juce::Rectangle<int>(0, 0, knobSize, knobSize)
                .withCentre(juce::Point<int>(col.getCentreX(), commonKnobCentreY));
            auto& knob = encoders[slot];
            knob.setBounds(knobBounds);
            const int valueBoxWidth = juce::jmax(px(32), juce::jmin(px(56), col.getWidth() - px(4)));
            knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, valueBoxWidth, juce::jmax(14, px(18)));
        }
    }

    auto utilityArea = juce::Rectangle<int>(hardwareBounds.getX(),
        hardwareBounds.getY() + labelHeight + selectorKnobSize + px(2),
        cellWidth * 2, px(72));
    auto utilityRow = utilityArea.removeFromTop(px(23));
    addFxButton.setBounds(utilityRow.removeFromLeft(cellWidth).reduced(px(2), px(1)));
    removeFxButton.setBounds(utilityRow.reduced(px(2), px(1)));
    utilityRow = utilityArea.removeFromTop(px(23));
    moveLeftButton.setBounds(utilityRow.removeFromLeft(cellWidth).reduced(px(2), px(1)));
    moveRightButton.setBounds(utilityRow.reduced(px(2), px(1)));
    utilityRow = utilityArea.removeFromTop(px(24));
    screenPreviousButton.setBounds(utilityRow.removeFromLeft(cellWidth).reduced(px(2), px(1)));
    screenNextButton.setBounds(utilityRow.reduced(px(2), px(1)));

    area.removeFromTop(px(5));
    const int footerHeight = px(26);
    const int mixHeight = juce::jmax(px(150), area.getHeight() - footerHeight);
    auto mixArea = area.removeFromTop(mixHeight)
        .withSizeKeepingCentre(contentWidth, mixHeight).reduced(px(2), 0);
    // Keep the ten MIX/SWITCH groups vertically centred in the available
    // lower deck instead of leaving an uneven empty strip beneath them.
    auto mixContent = mixArea.withSizeKeepingCentre(contentWidth,
        juce::jmin(mixArea.getHeight(), juce::jmax(110, px(150))));
    const int mixCellWidth = mixContent.getWidth() / 10;
    for (int i = 0; i < 10; ++i)
    {
        auto cell = i == 9 ? mixContent : mixContent.removeFromLeft(mixCellWidth);
        slotMixLabels[static_cast<std::size_t>(i)].setBounds(cell.removeFromTop(juce::jmax(16, px(18))));
        auto knobArea = cell.removeFromTop(px(82));
        const int mixKnobSize = juce::jmin(px(78), knobArea.getWidth() - px(6));
        slotMixSliders[static_cast<std::size_t>(i)].setBounds(
            juce::Rectangle<int>(0, 0, mixKnobSize, mixKnobSize)
                .withCentre(juce::Point<int>(knobArea.getCentreX(), knobArea.getCentreY())));
        auto switchArea = cell.removeFromTop(px(48));
        const int switchSize = juce::jmin(px(44), switchArea.getWidth() - px(6));
        slotFootswitches[static_cast<std::size_t>(i)].setBounds(
            juce::Rectangle<int>(0, 0, switchSize, switchSize)
                .withCentre(switchArea.getCentre()));
    }

    auto navigationFooter = area.removeFromBottom(footerHeight)
        .withSizeKeepingCentre(contentWidth, footerHeight);
    auto selectorFooter = navigationFooter.removeFromLeft(cellWidth * 2 + px(4));
    parameterPageButton.setBounds(selectorFooter.withSizeKeepingCentre(px(132), px(22)));

    auto footer = getLocalBounds().reduced(px(30), px(8)).removeFromBottom(px(20));
    footer = footer.withSizeKeepingCentre(contentWidth, footer.getHeight());
    statusLabel.setBounds(footer.removeFromRight(px(250)));
    if (skinGallery != nullptr)
        skinGallery->setBounds(getLocalBounds());
    if (aiStudioMode)
        aiStudio.toFront(false);
}