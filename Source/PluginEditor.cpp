#include "PluginEditor.h"
#include <cmath>

namespace
{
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
        default: return juce::Colour(0xff120b0e);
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
        default: return juce::Colour(0xff30191e);
    }
}
juce::Colour accentFor(int skin, float phase)
{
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
        default: return juce::Colour(0xffff685d);
    }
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

void styleKnob(juce::Slider& s, juce::Colour accent, juce::Colour text)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff55505a));
    s.setColour(juce::Slider::thumbColourId, text);
    s.setColour(juce::Slider::textBoxTextColourId, text);
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff111318));
    s.setColour(juce::Slider::textBoxOutlineColourId, accent.withAlpha(0.45f));
}
}

void GBDVMaterialLookAndFeel::setMaterial(int skin, float phase) noexcept
{
    currentSkin = juce::jlimit(1, 10, skin);
    animationPhase = phase;
}

void GBDVMaterialLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                                float pos, float start, float end, juce::Slider& s)
{
    const bool isModuleSelector = s.getName() == "module-selector";
    const float d = static_cast<float>(juce::jmin(w, h));
    const float r = d * (isModuleSelector ? 0.385f : 0.36f);
    const float cx = x + w * 0.5f, cy = y + h * (isModuleSelector ? 0.46f : 0.43f);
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

    const float ringRadius = r * (isModuleSelector ? 1.30f : 1.22f);
    juce::Path track;
    track.addCentredArc(cx, cy, ringRadius, ringRadius, 0.0f, start, end, true);
    g.setColour(accent.withAlpha(isModuleSelector ? 0.24f : 0.20f));
    g.strokePath(track, juce::PathStrokeType(isModuleSelector ? 5.0f : 3.2f,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float angle = start + pos * (end-start);
    juce::Path value;
    value.addCentredArc(cx, cy, ringRadius, ringRadius, 0.0f, start, angle, true);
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

    g.setGradientFill(juce::ColourGradient(light, cx-r*0.62f, cy-r*0.78f,
                                           dark, cx+r*0.78f, cy+r*0.82f, true));
    g.fillEllipse(cx-r, cy-r, r*2.0f, r*2.0f);
    g.setColour(mid.withAlpha(0.92f));
    g.drawEllipse(cx-r+1.2f, cy-r+1.2f, (r-1.2f)*2.0f, (r-1.2f)*2.0f,
                  isModuleSelector ? 2.4f : 1.2f);
    juce::Path highlightArc;
    highlightArc.addCentredArc(cx, cy, r*0.82f, r*0.82f, 0.0f,
                               start+0.18f, end-0.18f, true);
    g.setColour(juce::Colours::white.withAlpha(0.32f));
    g.strokePath(highlightArc, juce::PathStrokeType(1.2f));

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

    const float pointerLength = r * (isModuleSelector ? 0.76f : 0.72f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(cx+1.2f, cy+1.5f, cx+std::sin(angle)*pointerLength+1.2f,
               cy-std::cos(angle)*pointerLength+1.5f, isModuleSelector ? 5.0f : 3.4f);
    g.setColour(juce::Colours::white.withAlpha(0.96f));
    g.drawLine(cx, cy, cx+std::sin(angle)*pointerLength,
               cy-std::cos(angle)*pointerLength, isModuleSelector ? 3.0f : 2.0f);
    g.setColour(accent.brighter(0.55f));
    g.fillEllipse(cx-2.6f, cy-2.6f, 5.2f, 5.2f);
}

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(UniversalFXEngineAudioProcessor& p)
    : juce::AudioProcessorEditor(p), processorRef(p), pedalboard(p)
{
    addAndMakeVisible(pedalboard);
    titleLabel.setText("HUNTERICE RECORDS   /   GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    modeLabel.setText("DEVICE MODE", juce::dontSendNotification);
    modeLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(modeLabel);
    modeSelector.addItem("GUITAR PROCESSOR", 1);
    modeSelector.addItem("MODULAR RACK", 2);
    modeSelector.setSelectedId(1, juce::dontSendNotification);
    modeSelector.onChange = [this]
    {
        modularRack = modeSelector.getSelectedId() == 2;
        pedalboard.setDisplayMode(modularRack);
        resized();
        repaint();
    };
    addAndMakeVisible(modeSelector);

    skinLabel.setText("FINISH", juce::dontSendNotification);
    skinLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(skinLabel);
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
    skinSelector.setSelectedId(processorRef.getUiSkinId(), juce::dontSendNotification);
    skinSelector.onChange = [this]
    {
        processorRef.setUiSkinId(skinSelector.getSelectedId());
        applySkin();
    };
    addAndMakeVisible(skinSelector);

    scaleLabel.setText("SCALE", juce::dontSendNotification);
    scaleLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(scaleLabel);
    for (std::size_t i = 0; i < scaleButtons.size(); ++i)
    {
        auto& b = scaleButtons[i];
        b.setButtonText(juce::String(scaleValues[i]) + "%");
        b.setClickingTogglesState(true);
        b.setRadioGroupId(0x47424456);
        b.onClick = [this, i] { processorRef.setUiScalePercent(scaleValues[i]); applyUiScale(); };
        addAndMakeVisible(b);
    }

    selectorLabel.setText("MODULE SELECT", juce::dontSendNotification);
    selectorLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(selectorLabel);
    selectorKnob.setName("module-selector");
    selectorKnob.setLookAndFeel(&materialLookAndFeel);
    selectorKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    selectorKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    selectorKnob.setRange(0, 2, 1);
    selectorKnob.setValue(0, juce::dontSendNotification);
    selectorKnob.onValueChange = [this]
    {
        const int target = juce::roundToInt(selectorKnob.getValue());
        const int current = pedalboard.getSelectedEffectIndex();
        if (target != current)
        {
            pedalboard.selectEffectByIndex(target);
            selectorKnob.setValue(pedalboard.getSelectedEffectIndex(), juce::dontSendNotification);
        }
    };
    addAndMakeVisible(selectorKnob);

    for (int i = 0; i < 6; ++i)
    {
        auto& label = encoderLabels[static_cast<std::size_t>(i)];
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
        label.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        label.setText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i)), juce::dontSendNotification);
        addAndMakeVisible(label);

        auto& knob = encoders[static_cast<std::size_t>(i)];
        knob.setLookAndFeel(&materialLookAndFeel);
        knob.setRange(0.0, 1.0, 0.0001);
        knob.setTextValueSuffix("");
        styleKnob(knob, juce::Colour(0xffff786e), juce::Colours::white);
        knob.onValueChange = [this, i]
        {
            if (auto* parameter = mappedParameters[static_cast<std::size_t>(i)])
                parameter->setValueNotifyingHost(static_cast<float>(encoders[static_cast<std::size_t>(i)].getValue()));
        };
        addAndMakeVisible(knob);
    }

    previousButton.onClick = [this]
    {
        pedalboard.selectNextEffect(-1);
        selectorKnob.setValue(pedalboard.getSelectedEffectIndex(), juce::dontSendNotification);
        refreshHardwareControls();
    };
    nextButton.onClick = [this]
    {
        pedalboard.selectNextEffect(1);
        selectorKnob.setValue(pedalboard.getSelectedEffectIndex(), juce::dontSendNotification);
        refreshHardwareControls();
    };
    addAndMakeVisible(previousButton);
    addAndMakeVisible(nextButton);

    statusLabel.setText("MASTER BYPASS  /  HOST CONTROL", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(statusLabel);

    setResizable(false, false);
    applyUiScale();
    applySkin();
    refreshHardwareControls();
    startTimerHz(12);
}

UniversalFXEngineAudioProcessorEditor::~UniversalFXEngineAudioProcessorEditor()
{
    stopTimer();
    for (auto& knob : encoders) knob.setLookAndFeel(nullptr);
    selectorKnob.setLookAndFeel(nullptr);
}

void UniversalFXEngineAudioProcessorEditor::refreshHardwareControls()
{
    const int selected = pedalboard.getSelectedEffectIndex();
    selectorKnob.setValue(selected, juce::dontSendNotification);
    for (int i = 0; i < 6; ++i)
    {
        auto* parameter = pedalboard.getSelectedParameter(i);
        mappedParameters[static_cast<std::size_t>(i)] = parameter;
        auto& label = encoderLabels[static_cast<std::size_t>(i)];
        auto& knob = encoders[static_cast<std::size_t>(i)];
        label.setText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))
                      + "  " + pedalboard.getSelectedParameterName(i), juce::dontSendNotification);
        knob.setEnabled(parameter != nullptr);
        // Do not overwrite the value while the user is typing into the slider's
        // text editor. The timer may continue refreshing the other controls.
        if (parameter != nullptr && !knob.isMouseButtonDown()
            && !knob.hasKeyboardFocus(true))
            knob.setValue(parameter->getValue(), juce::dontSendNotification);

        if (parameter != nullptr)
        {
            knob.textFromValueFunction = [parameter](double v)
            {
                return parameter->getText(static_cast<float>(v), 8);
            };
            knob.valueFromTextFunction = [parameter](const juce::String& text)
            {
                return static_cast<double>(parameter->getValueForText(text));
            };
        }
        else
        {
            knob.textFromValueFunction = [](double) { return juce::String(); };
            knob.valueFromTextFunction = [](const juce::String&) { return 0.0; };
        }
    }
}

void UniversalFXEngineAudioProcessorEditor::applyUiScale()
{
    const int scale = processorRef.getUiScalePercent();
    scaleFactor = static_cast<float>(scale) / 100.0f;
    for (std::size_t i = 0; i < scaleButtons.size(); ++i)
        scaleButtons[i].setToggleState(scaleValues[i] == scale, juce::dontSendNotification);
    setSize(juce::roundToInt(baseWidth * scaleFactor), juce::roundToInt(baseHeight * scaleFactor));
    resized();
    applySkin();
}

void UniversalFXEngineAudioProcessorEditor::applySkin()
{
    const int skin = processorRef.getUiSkinId();
    const auto accent = accentFor(skin, animationPhase);
    const auto text = skin == 10 ? juce::Colour(0xff20262b) : juce::Colour(0xfff2edf0);
    materialLookAndFeel.setMaterial(skin, animationPhase);
    titleLabel.setColour(juce::Label::textColourId, text);
    titleLabel.setFont(juce::Font(juce::FontOptions(19.0f * scaleFactor).withStyle("Bold")));
    for (auto* label : { &modeLabel, &skinLabel, &scaleLabel, &selectorLabel })
        label->setColour(juce::Label::textColourId, text.withAlpha(0.78f));
    for (auto* combo : { &modeSelector, &skinSelector })
    {
        combo->setColour(juce::ComboBox::backgroundColourId, panelFor(skin));
        combo->setColour(juce::ComboBox::textColourId, text);
        combo->setColour(juce::ComboBox::outlineColourId, accent);
        combo->setColour(juce::ComboBox::arrowColourId, accent);
    }
    for (auto& b : scaleButtons)
    {
        b.setColour(juce::TextButton::buttonColourId, panelFor(skin));
        b.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.65f));
        b.setColour(juce::TextButton::textColourOffId, text.withAlpha(0.82f));
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
    for (auto* b : { &previousButton, &nextButton })
    {
        b->setColour(juce::TextButton::buttonColourId, panelFor(skin));
        b->setColour(juce::TextButton::textColourOffId, text);
    }
    statusLabel.setColour(juce::Label::textColourId, text.withAlpha(0.62f));
    statusLabel.setFont(juce::Font(juce::FontOptions(9.0f * scaleFactor).withStyle("Bold")));
    for (auto& knob : encoders) styleKnob(knob, accent, text);
    selectorKnob.setColour(juce::Slider::rotarySliderFillColourId, accent);
    selectorKnob.setColour(juce::Slider::rotarySliderOutlineColourId, accent.withAlpha(0.35f));
    repaint();
    if (skin == 3 || skin == 4) startTimerHz(30);
}

void UniversalFXEngineAudioProcessorEditor::timerCallback()
{
    animationPhase += 0.022f;
    if (animationPhase > 6.2831853f) animationPhase -= 6.2831853f;
    materialLookAndFeel.setMaterial(processorRef.getUiSkinId(), animationPhase);
    refreshHardwareControls();
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& g)
{
    const int skin = processorRef.getUiSkinId();
    const auto bg = backgroundFor(skin);
    const auto panel = panelFor(skin);
    const auto accent = accentFor(skin, animationPhase);
    g.fillAll(bg);
    auto outer = getLocalBounds().toFloat().reduced(12.0f * scaleFactor);
    g.setGradientFill(juce::ColourGradient(panel.brighter(0.16f), outer.getTopLeft(),
                                           bg.darker(0.35f), outer.getBottomRight(), false));
    g.fillRoundedRectangle(outer, 22.0f * scaleFactor);
    drawSkinSurface(g, outer.reduced(5.0f * scaleFactor), skin, accent, animationPhase);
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

    // Recessed hardware-control deck and engraved legends.
    auto deck = juce::Rectangle<float>(outer.getX() + 28.0f * scaleFactor,
        outer.getBottom() - 190.0f * scaleFactor, outer.getWidth() - 56.0f * scaleFactor,
        150.0f * scaleFactor);
    g.setColour(juce::Colours::black.withAlpha(0.26f));
    g.fillRoundedRectangle(deck, 13.0f * scaleFactor);
    g.setColour(accent.withAlpha(0.18f));
    g.drawRoundedRectangle(deck, 13.0f * scaleFactor, 1.0f * scaleFactor);
    g.setColour(juce::Colours::white.withAlpha(0.36f));
    g.setFont(juce::Font(juce::FontOptions(9.0f * scaleFactor).withStyle("Bold")));
    g.drawText("DEDICATED MODULE SELECTOR", selectorLabel.getBounds().translated(0, -13),
               juce::Justification::centred, false);
    g.drawText("ASSIGNABLE HARDWARE ENCODERS", deck.removeFromRight(350.0f * scaleFactor),
               juce::Justification::centred, false);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(28, 20);
    auto header = area.removeFromTop(38);
    titleLabel.setBounds(header.removeFromLeft(340));
    modeLabel.setBounds(header.removeFromRight(90));
    modeSelector.setBounds(header.removeFromRight(175).reduced(2));
    skinLabel.setBounds(header.removeFromRight(55));
    skinSelector.setBounds(header.removeFromRight(145).reduced(2));
    scaleLabel.setBounds(header.removeFromRight(45));
    for (auto& b : scaleButtons) b.setBounds(header.removeFromRight(39).reduced(1));

    area.removeFromTop(14);
    auto screenArea = area.removeFromTop(juce::roundToInt((modularRack ? 300.0f : 270.0f) * scaleFactor));
    const int screenWidth = juce::jmin(area.getWidth() - 140, modularRack ? 930 : 850);
    screenArea = screenArea.withSizeKeepingCentre(screenWidth, screenArea.getHeight());
    pedalboard.setBounds(screenArea);

    area.removeFromTop(10);
    auto hardware = area;
    auto left = hardware.removeFromLeft(220);
    selectorLabel.setBounds(left.removeFromTop(20));
    selectorKnob.setBounds(left.withSizeKeepingCentre(116, 105));
    auto right = hardware.reduced(12, 0);
    right.removeFromLeft(220);
    right.removeFromRight(8);
    const int colWidth = right.getWidth() / 6;
    for (int i = 0; i < 6; ++i)
    {
        auto col = right.removeFromLeft(colWidth);
        encoderLabels[static_cast<std::size_t>(i)].setBounds(col.removeFromTop(18));
        auto knobBounds = col.reduced(3, 0);
        auto& knob = encoders[static_cast<std::size_t>(i)];
        knob.setBounds(knobBounds);
        const int valueBoxWidth = juce::jmax(36, juce::jmin(68, knobBounds.getWidth() - 4));
        knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, valueBoxWidth, 18);
    }
    auto footer = getLocalBounds().reduced(30, 8).removeFromBottom(24);
    previousButton.setBounds(footer.removeFromLeft(90));
    footer.removeFromLeft(8);
    nextButton.setBounds(footer.removeFromLeft(90));
    statusLabel.setBounds(footer.removeFromRight(220));
}
