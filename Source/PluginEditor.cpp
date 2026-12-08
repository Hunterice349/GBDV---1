#include "PluginEditor.h"

#include <cmath>

namespace
{
juce::Colour getBackground(int skin)
{
    if (skin == 2) return juce::Colour(0xff10080b);
    if (skin == 3) return juce::Colour(0xff080d18);
    if (skin == 4) return juce::Colour(0xff07110e);
    return juce::Colour(0xff101216);
}

juce::Colour getPanelColour(int skin)
{
    if (skin == 2) return juce::Colour(0xff241116);
    if (skin == 3) return juce::Colour(0xff121b2c);
    if (skin == 4) return juce::Colour(0xff10221d);
    return juce::Colour(0xff24282e);
}

juce::Colour getAccent(int skin, float phase)
{
    if (skin == 2) return juce::Colour(0xffff5548);
    if (skin == 3)
        return juce::Colour::fromHSV(0.78f + 0.035f * std::sin(phase), 0.72f, 1.0f, 1.0f);
    if (skin == 4) return juce::Colour(0xff69ffc1);
    return juce::Colour(0xffb8c0ca);
}

void styleRotarySlider(juce::Slider& slider, juce::Colour accent,
                       juce::Colour text, float scale)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false,
                           juce::jmax(28, juce::roundToInt(58.0f * scale)),
                           juce::jmax(12, juce::roundToInt(18.0f * scale)));
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff4a4140));
    slider.setColour(juce::Slider::thumbColourId, text);
    slider.setColour(juce::Slider::textBoxTextColourId, text);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff17191d));
    slider.setColour(juce::Slider::textBoxOutlineColourId, accent.withAlpha(0.45f));
}

void styleLabel(juce::Label& label, juce::Colour text, float fontSize)
{
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, text);
    label.setFont(juce::Font(juce::FontOptions(fontSize).withStyle("Bold")));
}

void drawMaterialTexture(juce::Graphics& graphics, juce::Rectangle<float> area,
                         int skin, float phase, float scale, juce::Colour accent)
{
    if (skin == 1)
    {
        for (float y = area.getY() + 2.0f * scale; y < area.getBottom(); y += 4.0f * scale)
        {
            graphics.setColour(juce::Colours::white.withAlpha(0.035f));
            graphics.drawLine(area.getX() + 2.0f * scale, y,
                              area.getRight() - 2.0f * scale, y, 0.7f * scale);
        }
        for (float x = area.getX() + 7.0f * scale; x < area.getRight(); x += 31.0f * scale)
        {
            graphics.setColour(juce::Colours::black.withAlpha(0.10f));
            graphics.drawLine(x, area.getY(), x + 3.0f * scale, area.getBottom(), 0.8f * scale);
        }
    }
    else if (skin == 2)
    {
        for (float x = area.getX() - area.getHeight(); x < area.getRight(); x += 18.0f * scale)
        {
            graphics.setColour(accent.withAlpha(0.075f));
            graphics.drawLine(x, area.getBottom(), x + area.getHeight(), area.getY(), 1.0f * scale);
        }
        graphics.setColour(accent.withAlpha(0.18f));
        graphics.fillRect(area.getX() + 8.0f * scale, area.getY() + 8.0f * scale,
                          area.getWidth() - 16.0f * scale, 1.0f * scale);
    }
    else if (skin == 3)
    {
        for (int ribbon = 0; ribbon < 5; ++ribbon)
        {
            juce::Path wave;
            const auto yBase = area.getY() + area.getHeight()
                * (0.18f + 0.16f * static_cast<float>(ribbon));
            for (int point = 0; point <= 36; ++point)
            {
                const auto proportion = static_cast<float>(point) / 36.0f;
                const auto x = area.getX() + area.getWidth() * proportion;
                const auto y = yBase + std::sin(proportion * 6.2831853f
                    + phase * (0.8f + 0.12f * static_cast<float>(ribbon))
                    + static_cast<float>(ribbon)) * 5.0f * scale;
                if (point == 0) wave.startNewSubPath(x, y);
                else wave.lineTo(x, y);
            }
            graphics.setColour((ribbon % 2 == 0 ? accent : juce::Colour(0xff35d8ff))
                                   .withAlpha(0.12f + 0.025f * static_cast<float>(ribbon)));
            graphics.strokePath(wave, juce::PathStrokeType((1.1f + 0.25f * ribbon) * scale));
        }
    }
    else
    {
        const auto cell = 12.0f * scale;
        for (float y = area.getY(); y < area.getBottom(); y += cell)
            for (float x = area.getX(); x < area.getRight(); x += cell)
            {
                const auto parity = (static_cast<int>((x - area.getX()) / cell)
                                   + static_cast<int>((y - area.getY()) / cell)) % 2;
                graphics.setColour((parity == 0 ? juce::Colours::white : juce::Colours::black)
                                       .withAlpha(0.035f));
                graphics.fillRect(x, y, cell * 0.48f, cell * 0.48f);
            }

        graphics.setColour(accent.withAlpha(0.15f));
        for (int row = 0; row < 3; ++row)
        {
            const auto y = area.getY() + area.getHeight() * (0.25f + 0.25f * row);
            graphics.drawLine(area.getX() + 10.0f * scale, y,
                              area.getRight() - 10.0f * scale, y, 0.8f * scale);
            graphics.fillEllipse(area.getRight() - 14.0f * scale, y - 2.0f * scale,
                                 4.0f * scale, 4.0f * scale);
        }
    }

    const auto rivetRadius = 2.2f * scale;
    graphics.setColour(juce::Colours::white.withAlpha(skin == 1 ? 0.48f : 0.24f));
    for (const auto point : {
             juce::Point<float>(area.getX() + 9.0f * scale, area.getY() + 9.0f * scale),
             juce::Point<float>(area.getRight() - 9.0f * scale, area.getY() + 9.0f * scale),
             juce::Point<float>(area.getX() + 9.0f * scale, area.getBottom() - 9.0f * scale),
             juce::Point<float>(area.getRight() - 9.0f * scale, area.getBottom() - 9.0f * scale) })
        graphics.fillEllipse(point.x - rivetRadius, point.y - rivetRadius,
                             rivetRadius * 2.0f, rivetRadius * 2.0f);
}
}

void GBDVMaterialLookAndFeel::setMaterial(int skin, float phase) noexcept
{
    currentSkin = juce::jlimit(1, 4, skin);
    animationPhase = phase;
}

void GBDVMaterialLookAndFeel::drawRotarySlider(
    juce::Graphics& graphics,
    int x,
    int y,
    int width,
    int height,
    float sliderPosition,
    float rotaryStartAngle,
    float rotaryEndAngle,
    juce::Slider& slider)
{
    const auto diameter = static_cast<float>(juce::jmin(width, height));
    const auto radius = diameter * 0.39f;
    const auto centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const auto centreY = static_cast<float>(y) + static_cast<float>(height) * 0.47f;
    const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
    const auto dark = currentSkin == 1 ? juce::Colour(0xff343b43)
        : (currentSkin == 3 ? juce::Colour(0xff19233b) : juce::Colour(0xff19191e));
    const auto light = currentSkin == 1 ? juce::Colour(0xffc5cbd0)
        : (currentSkin == 3 ? juce::Colour(0xff8be9ff) : juce::Colour(0xff6d7079));

    graphics.setColour(juce::Colours::black.withAlpha(0.55f));
    graphics.fillEllipse(centreX - radius - 2.0f, centreY - radius + 2.5f,
                         (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);

    juce::Path track;
    track.addCentredArc(centreX, centreY, radius * 1.18f, radius * 1.18f,
                        0.0f, rotaryStartAngle, rotaryEndAngle, true);
    graphics.setColour(accent.withAlpha(0.22f));
    graphics.strokePath(track, juce::PathStrokeType(3.0f));

    juce::Path valueArc;
    const auto angle = rotaryStartAngle
        + sliderPosition * (rotaryEndAngle - rotaryStartAngle);
    valueArc.addCentredArc(centreX, centreY, radius * 1.18f, radius * 1.18f,
                           0.0f, rotaryStartAngle, angle, true);
    graphics.setColour(accent.withAlpha(0.95f));
    graphics.strokePath(valueArc, juce::PathStrokeType(3.4f));

    const auto knobBounds = juce::Rectangle<float>(
        centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);
    graphics.setGradientFill(juce::ColourGradient(
        light, centreX - radius * 0.55f, centreY - radius * 0.7f,
        dark, centreX + radius * 0.7f, centreY + radius * 0.8f, true));
    graphics.fillEllipse(knobBounds);

    graphics.setColour(juce::Colours::white.withAlpha(0.22f));
    graphics.drawEllipse(knobBounds.reduced(1.0f), 1.0f);
    graphics.setColour(accent.withAlpha(0.55f));
    graphics.drawEllipse(knobBounds.reduced(radius * 0.17f), 1.0f);

    for (int tick = 0; tick <= 10; ++tick)
    {
        const auto tickAngle = rotaryStartAngle
            + (rotaryEndAngle - rotaryStartAngle) * static_cast<float>(tick) / 10.0f;
        const auto inner = radius * 1.28f;
        const auto outer = radius * (tick % 5 == 0 ? 1.48f : 1.40f);
        graphics.setColour(accent.withAlpha(tick % 5 == 0 ? 0.9f : 0.38f));
        graphics.drawLine(centreX + std::sin(tickAngle) * inner,
                          centreY - std::cos(tickAngle) * inner,
                          centreX + std::sin(tickAngle) * outer,
                          centreY - std::cos(tickAngle) * outer,
                          tick % 5 == 0 ? 1.4f : 0.8f);
    }

    const auto pointerLength = radius * 0.72f;
    graphics.setColour(juce::Colours::white.withAlpha(0.95f));
    graphics.drawLine(centreX, centreY,
                      centreX + std::sin(angle) * pointerLength,
                      centreY - std::cos(angle) * pointerLength,
                      juce::jmax(1.4f, radius * 0.075f));
    graphics.setColour(accent.brighter(0.25f));
    graphics.fillEllipse(centreX - radius * 0.10f, centreY - radius * 0.10f,
                         radius * 0.20f, radius * 0.20f);

    if (currentSkin == 3 || currentSkin == 4)
    {
        graphics.setColour(accent.withAlpha(0.12f + 0.05f * std::sin(animationPhase)));
        graphics.drawEllipse(knobBounds.expanded(2.0f), 1.2f);
    }
}

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(
    UniversalFXEngineAudioProcessor& processor)
    : juce::AudioProcessorEditor(processor),
      processorRef(processor),
      pedalboard(processor)
{
    addAndMakeVisible(pedalboard);
    titleLabel.setText("HUNTERICE RECORDS  /  GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    skinLabel.setText("SKIN", juce::dontSendNotification);
    skinLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(skinLabel);
    skinSelector.addItem("01  /  IRONWORKS", 1);
    skinSelector.addItem("02  /  NEON EMBER", 2);
    skinSelector.addItem("03  /  AURORA MOTION", 3);
    skinSelector.addItem("04  /  CYBER PULSE", 4);
    skinSelector.setSelectedId(processorRef.getUiSkinId(), juce::dontSendNotification);
    skinSelector.onChange = [this]
    {
        processorRef.setUiSkinId(skinSelector.getSelectedId());
        applySkin();
    };
    addAndMakeVisible(skinSelector);

    scaleLabel.setText("UI SCALE", juce::dontSendNotification);
    scaleLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(scaleLabel);

    for (std::size_t index = 0; index < scaleButtons.size(); ++index)
    {
        auto& button = scaleButtons[index];
        button.setButtonText(juce::String(scaleValues[index]) + "%");
        button.setClickingTogglesState(true);
        button.setRadioGroupId(0x47424456);
        button.onClick = [this, index]
        {
            processorRef.setUiScalePercent(scaleValues[index]);
            applyUiScale();
        };
        addAndMakeVisible(button);
    }

    overdriveHeader.setText("01  /  OVERDRIVE", juce::dontSendNotification);
    fuzzHeader.setText("02  /  FUZZ", juce::dontSendNotification);
    chorusHeader.setText("03  /  CHORUS", juce::dontSendNotification);
    for (auto* header : { &overdriveHeader, &fuzzHeader, &chorusHeader })
        addAndMakeVisible(*header);

    driveLabel.setText("DRIVE", juce::dontSendNotification);
    toneLabel.setText("TONE", juce::dontSendNotification);
    levelLabel.setText("LEVEL", juce::dontSendNotification);
    mixLabel.setText("MIX", juce::dontSendNotification);
    fuzzDriveLabel.setText("DRIVE", juce::dontSendNotification);
    fuzzToneLabel.setText("TONE", juce::dontSendNotification);
    fuzzLevelLabel.setText("LEVEL", juce::dontSendNotification);
    fuzzMixLabel.setText("MIX", juce::dontSendNotification);
    chorusRateLabel.setText("RATE", juce::dontSendNotification);
    chorusDepthLabel.setText("DEPTH", juce::dontSendNotification);
    chorusMixLabel.setText("MIX", juce::dontSendNotification);
    chorusFeedbackLabel.setText("FEEDBACK", juce::dontSendNotification);
    chorusToneLabel.setText("TONE", juce::dontSendNotification);
    chorusWidthLabel.setText("WIDTH", juce::dontSendNotification);

    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel,
                         &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel,
                         &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel,
                         &chorusFeedbackLabel, &chorusToneLabel, &chorusWidthLabel })
        addAndMakeVisible(*label);

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider,
                          &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider,
                          &chorusFeedbackSlider, &chorusToneSlider, &chorusWidthSlider })
    {
        slider->setLookAndFeel(&materialLookAndFeel);
        addAndMakeVisible(*slider);
    }

    driveSlider.setRange(0.0, 36.0, 0.01);
    driveSlider.setTextValueSuffix(" dB");
    toneSlider.setRange(0.0, 1.0, 0.001);
    toneSlider.textFromValueFunction = [](double value)
    {
        return juce::String(700.0 * std::pow(20.0, value), 0).trim() + " Hz";
    };
    levelSlider.setRange(-24.0, 12.0, 0.01);
    levelSlider.setTextValueSuffix(" dB");
    mixSlider.setRange(0.0, 100.0, 0.1);
    mixSlider.setTextValueSuffix(" %");

    fuzzDriveSlider.setRange(0.0, 48.0, 0.01);
    fuzzDriveSlider.setTextValueSuffix(" dB");
    fuzzToneSlider.setRange(0.0, 1.0, 0.001);
    fuzzToneSlider.textFromValueFunction = [](double value)
    {
        return juce::String(500.0 * std::pow(24.0, value), 0).trim() + " Hz";
    };
    fuzzLevelSlider.setRange(-24.0, 12.0, 0.01);
    fuzzLevelSlider.setTextValueSuffix(" dB");
    fuzzMixSlider.setRange(0.0, 100.0, 0.1);
    fuzzMixSlider.setTextValueSuffix(" %");

    chorusRateSlider.setRange(0.05, 5.0, 0.01);
    chorusRateSlider.setTextValueSuffix(" Hz");
    chorusDepthSlider.setRange(0.0, 100.0, 0.1);
    chorusDepthSlider.setTextValueSuffix(" %");
    chorusMixSlider.setRange(0.0, 100.0, 0.1);
    chorusMixSlider.setTextValueSuffix(" %");
    chorusFeedbackSlider.setRange(0.0, 45.0, 0.1);
    chorusFeedbackSlider.setTextValueSuffix(" %");
    chorusToneSlider.setRange(0.0, 100.0, 0.1);
    chorusToneSlider.setTextValueSuffix(" %");
    chorusWidthSlider.setRange(0.0, 100.0, 0.1);
    chorusWidthSlider.setTextValueSuffix(" %");

    for (auto* button : { &enabledButton, &fuzzEnabledButton, &chorusEnabledButton })
    {
        button->setClickingTogglesState(true);
        addAndMakeVisible(*button);
    }

    auto& state = processorRef.getParameterState();
    driveAttachment = std::make_unique<SliderAttachment>(state, "drive", driveSlider);
    toneAttachment = std::make_unique<SliderAttachment>(state, "tone", toneSlider);
    levelAttachment = std::make_unique<SliderAttachment>(state, "level", levelSlider);
    mixAttachment = std::make_unique<SliderAttachment>(state, "mix", mixSlider);
    enabledAttachment = std::make_unique<ButtonAttachment>(state, "enabled", enabledButton);

    fuzzDriveAttachment = std::make_unique<SliderAttachment>(state, "fuzzDrive", fuzzDriveSlider);
    fuzzToneAttachment = std::make_unique<SliderAttachment>(state, "fuzzTone", fuzzToneSlider);
    fuzzLevelAttachment = std::make_unique<SliderAttachment>(state, "fuzzLevel", fuzzLevelSlider);
    fuzzMixAttachment = std::make_unique<SliderAttachment>(state, "fuzzMix", fuzzMixSlider);
    fuzzEnabledAttachment = std::make_unique<ButtonAttachment>(state, "fuzzEnabled", fuzzEnabledButton);

    chorusRateAttachment = std::make_unique<SliderAttachment>(state, "chorusRate", chorusRateSlider);
    chorusDepthAttachment = std::make_unique<SliderAttachment>(state, "chorusDepth", chorusDepthSlider);
    chorusMixAttachment = std::make_unique<SliderAttachment>(state, "chorusMix", chorusMixSlider);
    chorusFeedbackAttachment = std::make_unique<SliderAttachment>(state, "chorusFeedback", chorusFeedbackSlider);
    chorusToneAttachment = std::make_unique<SliderAttachment>(state, "chorusTone", chorusToneSlider);
    chorusWidthAttachment = std::make_unique<SliderAttachment>(state, "chorusWidth", chorusWidthSlider);
    chorusEnabledAttachment = std::make_unique<ButtonAttachment>(state, "chorusEnabled", chorusEnabledButton);

    setResizable(false, false);
    applyUiScale();
    applySkin();
}

UniversalFXEngineAudioProcessorEditor::~UniversalFXEngineAudioProcessorEditor()
{
    stopTimer();
    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider,
                          &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider,
                          &chorusFeedbackSlider, &chorusToneSlider, &chorusWidthSlider })
        slider->setLookAndFeel(nullptr);
}

void UniversalFXEngineAudioProcessorEditor::applyUiScale()
{
    const auto selectedScale = processorRef.getUiScalePercent();
    scaleFactor = static_cast<float>(selectedScale) / 100.0f;

    for (std::size_t index = 0; index < scaleButtons.size(); ++index)
        scaleButtons[index].setToggleState(scaleValues[index] == selectedScale,
                                           juce::dontSendNotification);

    setSize(juce::roundToInt(static_cast<float>(baseWidth) * scaleFactor),
            juce::roundToInt(static_cast<float>(baseHeight) * scaleFactor));
    applySkin();
}

void UniversalFXEngineAudioProcessorEditor::applySkin()
{
    const auto skin = processorRef.getUiSkinId();
    const auto accent = getAccent(skin, animationPhase);
    const auto text = juce::Colour(0xfff2edf0);

    materialLookAndFeel.setMaterial(skin, animationPhase);
    titleLabel.setColour(juce::Label::textColourId, text);
    titleLabel.setFont(juce::Font(juce::FontOptions(23.0f * scaleFactor).withStyle("Bold")));
    skinLabel.setColour(juce::Label::textColourId, text.withAlpha(0.75f));
    scaleLabel.setColour(juce::Label::textColourId, text.withAlpha(0.75f));

    skinSelector.setColour(juce::ComboBox::backgroundColourId, getPanelColour(skin));
    skinSelector.setColour(juce::ComboBox::textColourId, text);
    skinSelector.setColour(juce::ComboBox::outlineColourId, accent);
    skinSelector.setColour(juce::ComboBox::arrowColourId, accent);

    for (auto* header : { &overdriveHeader, &fuzzHeader, &chorusHeader })
        styleLabel(*header, accent, 14.0f * scaleFactor);
    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel,
                         &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel,
                         &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel,
                         &chorusFeedbackLabel, &chorusToneLabel, &chorusWidthLabel })
        styleLabel(*label, text.withAlpha(0.95f), 14.0f * scaleFactor);

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider,
                          &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider,
                          &chorusFeedbackSlider, &chorusToneSlider, &chorusWidthSlider })
        styleRotarySlider(*slider, accent, text, scaleFactor);

    for (auto* button : { &enabledButton, &fuzzEnabledButton, &chorusEnabledButton })
    {
        button->setColour(juce::ToggleButton::textColourId, text);
        button->setColour(juce::ToggleButton::tickColourId, accent);
        button->setColour(juce::ToggleButton::tickDisabledColourId, accent.withAlpha(0.35f));
        button->setColour(juce::TextButton::buttonColourId, getPanelColour(skin));
        button->setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.45f));
    }

    for (auto& button : scaleButtons)
    {
        button.setColour(juce::TextButton::buttonColourId, getPanelColour(skin));
        button.setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.65f));
        button.setColour(juce::TextButton::textColourOffId, text.withAlpha(0.82f));
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }

    repaint();

    if (skin == 3 || skin == 4)
        startTimerHz(30);
    else
        stopTimer();
}

void UniversalFXEngineAudioProcessorEditor::timerCallback()
{
    animationPhase += 0.022f;
    if (animationPhase > 6.2831853f)
        animationPhase -= 6.2831853f;

    materialLookAndFeel.setMaterial(processorRef.getUiSkinId(), animationPhase);
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    const auto skin = processorRef.getUiSkinId();
    const auto background = getBackground(skin);
    const auto panelColour = getPanelColour(skin);
    const auto accent = getAccent(skin, animationPhase);
    const auto gap = 14.0f * scaleFactor;

    graphics.fillAll(background);
    auto outer = getLocalBounds().toFloat().reduced(12.0f * scaleFactor);
    graphics.setGradientFill(juce::ColourGradient(
        panelColour.brighter(0.12f), outer.getTopLeft(),
        background.darker(0.25f), outer.getBottomRight(), false));
    graphics.fillRoundedRectangle(outer, 16.0f * scaleFactor);
    drawMaterialTexture(graphics, outer, skin, animationPhase, scaleFactor, accent);

    for (int glow = 3; glow >= 1; --glow)
    {
        graphics.setColour(accent.withAlpha(0.025f * static_cast<float>(4 - glow)));
        graphics.drawRoundedRectangle(outer.expanded(static_cast<float>(glow) * scaleFactor),
                                      (17.0f + static_cast<float>(glow)) * scaleFactor,
                                      2.0f * scaleFactor);
    }
    graphics.setColour(accent.withAlpha(0.82f));
    graphics.drawRoundedRectangle(outer, 16.0f * scaleFactor, 1.2f * scaleFactor);

    auto content = outer.reduced(18.0f * scaleFactor);
    content.removeFromTop(300.0f * scaleFactor);
    content.removeFromBottom(30.0f * scaleFactor);
    const auto width = (content.getWidth() - gap * 2.0f) / 3.0f;

    for (int index = 0; index < 3; ++index)
    {
        const auto panel = juce::Rectangle<float>(
            content.getX() + static_cast<float>(index) * (width + gap),
            content.getY(), width, content.getHeight());

        graphics.setGradientFill(juce::ColourGradient(
            panelColour.brighter(0.12f), panel.getTopLeft(),
            panelColour.darker(0.62f), panel.getBottomRight(), false));
        graphics.fillRoundedRectangle(panel, 12.0f * scaleFactor);
        drawMaterialTexture(graphics, panel, skin, animationPhase + index * 0.7f,
                            scaleFactor, accent);

        graphics.setColour(accent.withAlpha(0.24f));
        graphics.drawRoundedRectangle(panel.expanded(2.0f * scaleFactor),
                                      13.0f * scaleFactor, 3.0f * scaleFactor);
        graphics.setColour(accent.withAlpha(0.82f));
        graphics.drawRoundedRectangle(panel, 12.0f * scaleFactor, 1.1f * scaleFactor);

        graphics.setColour(accent.withAlpha(0.72f));
        graphics.fillRoundedRectangle(
            juce::Rectangle<float>(panel.getX() + 14.0f * scaleFactor,
                                   panel.getY() + 14.0f * scaleFactor,
                                   3.0f * scaleFactor, 28.0f * scaleFactor),
            1.5f * scaleFactor);
    }

    graphics.setColour(accent.withAlpha(0.88f));
    graphics.setFont(juce::Font(juce::FontOptions(10.0f * scaleFactor)));
    graphics.drawFittedText("SERIAL PEDAL PATH   /   OVERDRIVE  >  FUZZ  >  CHORUS",
        outer.toNearestInt().removeFromBottom(20 * juce::roundToInt(scaleFactor)),
        juce::Justification::centred, 1);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    const auto s = scaleFactor;
    auto area = getLocalBounds().reduced(juce::roundToInt(28.0f * s));
    auto header = area.removeFromTop(juce::roundToInt(56.0f * s));

    titleLabel.setBounds(header.removeFromLeft(juce::roundToInt(400.0f * s)));
    skinLabel.setBounds(header.removeFromLeft(juce::roundToInt(48.0f * s)));
    skinSelector.setBounds(header.removeFromLeft(juce::roundToInt(190.0f * s))
                               .reduced(2 * juce::roundToInt(s), juce::roundToInt(8.0f * s)));
    scaleLabel.setBounds(header.removeFromLeft(juce::roundToInt(68.0f * s)));
    for (auto& button : scaleButtons)
        button.setBounds(header.removeFromLeft(juce::roundToInt(49.0f * s))
                             .reduced(juce::roundToInt(2.0f * s),
                                      juce::roundToInt(8.0f * s)));

    pedalboard.setBounds(area.removeFromTop(juce::roundToInt(238.0f * s)));
    area.removeFromTop(juce::roundToInt(12.0f * s));
    area.removeFromBottom(juce::roundToInt(28.0f * s));

    const auto gap = juce::roundToInt(14.0f * s);
    const auto sectionWidth = (area.getWidth() - gap * 2) / 3;
    auto overdriveArea = area.removeFromLeft(sectionWidth).reduced(
        juce::roundToInt(12.0f * s), juce::roundToInt(8.0f * s));
    area.removeFromLeft(gap);
    auto fuzzArea = area.removeFromLeft(sectionWidth).reduced(
        juce::roundToInt(12.0f * s), juce::roundToInt(8.0f * s));
    area.removeFromLeft(gap);
    auto chorusArea = area.reduced(juce::roundToInt(12.0f * s),
                                   juce::roundToInt(8.0f * s));

    const auto configureFour = [s](juce::Rectangle<int> section, juce::Label* labels[],
                                   juce::Slider* sliders[], juce::Label& title,
                                   juce::ToggleButton& button)
    {
        title.setBounds(section.removeFromTop(juce::roundToInt(38.0f * s)));
        auto buttonArea = section.removeFromBottom(juce::roundToInt(44.0f * s));
        section.removeFromTop(juce::roundToInt(8.0f * s));
        const auto columnWidth = section.getWidth() / 4;
        for (int index = 0; index < 4; ++index)
        {
            auto column = section.removeFromLeft(columnWidth);
            labels[index]->setBounds(column.removeFromTop(juce::roundToInt(24.0f * s)));
            sliders[index]->setBounds(column.reduced(juce::roundToInt(2.0f * s), 0));
        }
        button.setBounds(buttonArea.withSizeKeepingCentre(
            juce::jmin(juce::roundToInt(190.0f * s), buttonArea.getWidth()),
            juce::roundToInt(32.0f * s)));
    };

    juce::Label* odLabels[] { &driveLabel, &toneLabel, &levelLabel, &mixLabel };
    juce::Slider* odSliders[] { &driveSlider, &toneSlider, &levelSlider, &mixSlider };
    juce::Label* fuzzLabels[] { &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel };
    juce::Slider* fuzzSliders[] { &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider };

    configureFour(overdriveArea, odLabels, odSliders, overdriveHeader, enabledButton);
    configureFour(fuzzArea, fuzzLabels, fuzzSliders, fuzzHeader, fuzzEnabledButton);

    chorusHeader.setBounds(chorusArea.removeFromTop(juce::roundToInt(38.0f * s)));
    auto chorusButtonArea = chorusArea.removeFromBottom(juce::roundToInt(44.0f * s));
    chorusArea.removeFromTop(juce::roundToInt(8.0f * s));

    const auto chorusColumnWidth = chorusArea.getWidth() / 6;
    juce::Label* chorusLabels[] {
        &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel,
        &chorusFeedbackLabel, &chorusToneLabel, &chorusWidthLabel
    };
    juce::Slider* chorusSliders[] {
        &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider,
        &chorusFeedbackSlider, &chorusToneSlider, &chorusWidthSlider
    };
    for (int index = 0; index < 6; ++index)
    {
        auto column = chorusArea.removeFromLeft(chorusColumnWidth);
        chorusLabels[index]->setBounds(column.removeFromTop(juce::roundToInt(24.0f * s)));
        chorusSliders[index]->setBounds(column.reduced(juce::roundToInt(1.0f * s), 0));
    }
    chorusEnabledButton.setBounds(chorusButtonArea.withSizeKeepingCentre(
        juce::jmin(juce::roundToInt(190.0f * s), chorusButtonArea.getWidth()),
        juce::roundToInt(32.0f * s)));
}
