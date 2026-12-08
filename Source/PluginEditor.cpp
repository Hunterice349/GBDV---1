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

void styleRotarySlider(juce::Slider& slider, juce::Colour accent, juce::Colour text)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 19);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff4a4140));
    slider.setColour(juce::Slider::thumbColourId, text);
    slider.setColour(juce::Slider::textBoxTextColourId, text);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff17191d));
    slider.setColour(juce::Slider::textBoxOutlineColourId, accent.withAlpha(0.45f));
}

void styleLabel(juce::Label& label, juce::Colour text, float fontSize = 12.0f)
{
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, text);
    label.setFont(juce::Font(juce::FontOptions(fontSize).withStyle("Bold")));
}
}

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(
    UniversalFXEngineAudioProcessor& processor)
    : juce::AudioProcessorEditor(processor)
{
    titleLabel.setText("HUNTERICE RECORDS  /  GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    titleLabel.setFont(juce::Font(juce::FontOptions(23.0f).withStyle("Bold")));
    addAndMakeVisible(titleLabel);

    skinLabel.setText("SKIN", juce::dontSendNotification);
    skinLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(skinLabel);
    skinSelector.addItem("01  /  IRONWORKS", 1);
    skinSelector.addItem("02  /  NEON EMBER", 2);
    skinSelector.addItem("03  /  AURORA MOTION", 3);
    skinSelector.addItem("04  /  CYBER PULSE", 4);
    skinSelector.setSelectedId(2, juce::dontSendNotification);
    skinSelector.onChange = [this] { applySkin(); };
    addAndMakeVisible(skinSelector);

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

    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel,
                         &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel,
                         &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel })
        addAndMakeVisible(*label);

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider,
                          &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider })
        addAndMakeVisible(*slider);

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

    for (auto* button : { &enabledButton, &fuzzEnabledButton, &chorusEnabledButton })
    {
        button->setClickingTogglesState(true);
        addAndMakeVisible(*button);
    }

    auto& state = processor.getParameterState();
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
    chorusEnabledAttachment = std::make_unique<ButtonAttachment>(state, "chorusEnabled", chorusEnabledButton);

    setSize(1120, 650);
    setResizable(true, true);
    setResizeLimits(900, 520, 1600, 1000);
    applySkin();
    startTimerHz(30);
}

void UniversalFXEngineAudioProcessorEditor::applySkin()
{
    const auto skin = skinSelector.getSelectedId();
    const auto accent = getAccent(skin, animationPhase);
    const auto text = juce::Colour(0xfff2edf0);

    titleLabel.setColour(juce::Label::textColourId, text);
    skinLabel.setColour(juce::Label::textColourId, text.withAlpha(0.75f));
    skinSelector.setColour(juce::ComboBox::backgroundColourId, getPanelColour(skin));
    skinSelector.setColour(juce::ComboBox::textColourId, text);
    skinSelector.setColour(juce::ComboBox::outlineColourId, accent);
    skinSelector.setColour(juce::ComboBox::arrowColourId, accent);

    for (auto* header : { &overdriveHeader, &fuzzHeader, &chorusHeader })
        styleLabel(*header, accent, 14.0f);
    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel,
                         &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel,
                         &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel })
        styleLabel(*label, text.withAlpha(0.88f));

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider,
                          &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider })
        styleRotarySlider(*slider, accent, text);

    for (auto* button : { &enabledButton, &fuzzEnabledButton, &chorusEnabledButton })
    {
        button->setColour(juce::ToggleButton::textColourId, text);
        button->setColour(juce::ToggleButton::tickColourId, accent);
        button->setColour(juce::ToggleButton::tickDisabledColourId, accent.withAlpha(0.35f));
    }
    repaint();
}

void UniversalFXEngineAudioProcessorEditor::timerCallback()
{
    animationPhase += 0.025f;
    if (animationPhase > 6.2831853f)
        animationPhase -= 6.2831853f;

    if (skinSelector.getSelectedId() == 3)
        applySkin();
    else
        repaint();
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    const auto skin = skinSelector.getSelectedId();
    const auto background = getBackground(skin);
    const auto panelColour = getPanelColour(skin);
    const auto accent = getAccent(skin, animationPhase);
    const auto secondary = skin == 3 ? juce::Colour(0xff35d8ff)
        : (skin == 4 ? juce::Colour(0xffd8ff58) : accent.brighter(0.22f));

    graphics.fillAll(background);
    auto outer = getLocalBounds().toFloat().reduced(12.0f);
    graphics.setColour(panelColour);
    graphics.fillRoundedRectangle(outer, 16.0f);

    for (int glow = 3; glow >= 1; --glow)
    {
        graphics.setColour(accent.withAlpha(0.025f * static_cast<float>(4 - glow)));
        graphics.drawRoundedRectangle(outer.expanded(static_cast<float>(glow)),
                                      17.0f + static_cast<float>(glow), 2.0f);
    }
    graphics.setColour(accent.withAlpha(0.8f));
    graphics.drawRoundedRectangle(outer, 16.0f, 1.2f);

    auto content = outer.reduced(18.0f);
    content.removeFromTop(70.0f);
    content.removeFromBottom(30.0f);
    const auto gap = 14.0f;
    const auto width = (content.getWidth() - gap * 2.0f) / 3.0f;

    for (int index = 0; index < 3; ++index)
    {
        const auto panel = juce::Rectangle<float>(
            content.getX() + static_cast<float>(index) * (width + gap),
            content.getY(), width, content.getHeight());

        graphics.setColour(panelColour.darker(0.45f));
        graphics.fillRoundedRectangle(panel, 12.0f);
        graphics.setColour(accent.withAlpha(0.22f));
        graphics.drawRoundedRectangle(panel.expanded(2.0f), 13.0f, 4.0f);
        graphics.setColour(accent.withAlpha(0.82f));
        graphics.drawRoundedRectangle(panel, 12.0f, 1.1f);

        graphics.setColour(accent.withAlpha(0.7f));
        graphics.fillRoundedRectangle(
            juce::Rectangle<float>(panel.getX() + 14.0f, panel.getY() + 14.0f, 3.0f, 28.0f),
            1.5f);

        if (skin != 1)
        {
            const auto sweep = panel.getX() + 20.0f
                + (panel.getWidth() - 40.0f) * (0.5f + 0.5f * std::sin(animationPhase + index));
            graphics.setColour(secondary.withAlpha(0.16f));
            graphics.drawLine(sweep, panel.getY() + 48.0f,
                              sweep + 24.0f, panel.getBottom() - 22.0f, 2.0f);
        }
    }

    graphics.setColour(accent.withAlpha(0.8f));
    graphics.setFont(juce::Font(juce::FontOptions(10.0f)));
    graphics.drawFittedText("SERIAL PEDAL PATH   /   OVERDRIVE  >  FUZZ  >  CHORUS",
        outer.toNearestInt().removeFromBottom(20), juce::Justification::centred, 1);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(28);
    auto header = area.removeFromTop(56);
    titleLabel.setBounds(header.removeFromLeft(header.getWidth() - 230));
    skinLabel.setBounds(header.removeFromLeft(52));
    skinSelector.setBounds(header.reduced(2, 8));
    area.removeFromTop(18);
    area.removeFromBottom(28);

    constexpr int gap = 14;
    const auto sectionWidth = (area.getWidth() - gap * 2) / 3;
    auto overdriveArea = area.removeFromLeft(sectionWidth).reduced(12, 8);
    area.removeFromLeft(gap);
    auto fuzzArea = area.removeFromLeft(sectionWidth).reduced(12, 8);
    area.removeFromLeft(gap);
    auto chorusArea = area.reduced(12, 8);

    const auto configureFour = [](juce::Rectangle<int> section, juce::Label* labels[],
                                  juce::Slider* sliders[], juce::Label& title,
                                  juce::ToggleButton& button)
    {
        title.setBounds(section.removeFromTop(38));
        auto buttonArea = section.removeFromBottom(44);
        section.removeFromTop(8);
        const auto columnWidth = section.getWidth() / 4;
        for (int index = 0; index < 4; ++index)
        {
            auto column = section.removeFromLeft(columnWidth);
            labels[index]->setBounds(column.removeFromTop(24));
            sliders[index]->setBounds(column.reduced(2, 0));
        }
        button.setBounds(buttonArea.withSizeKeepingCentre(
            juce::jmin(190, buttonArea.getWidth()), 32));
    };

    juce::Label* odLabels[] { &driveLabel, &toneLabel, &levelLabel, &mixLabel };
    juce::Slider* odSliders[] { &driveSlider, &toneSlider, &levelSlider, &mixSlider };
    juce::Label* fuzzLabels[] { &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel };
    juce::Slider* fuzzSliders[] { &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider };

    configureFour(overdriveArea, odLabels, odSliders, overdriveHeader, enabledButton);
    configureFour(fuzzArea, fuzzLabels, fuzzSliders, fuzzHeader, fuzzEnabledButton);

    chorusHeader.setBounds(chorusArea.removeFromTop(38));
    auto chorusButtonArea = chorusArea.removeFromBottom(44);
    chorusArea.removeFromTop(8);
    const auto columnWidth = chorusArea.getWidth() / 3;
    juce::Label* chorusLabels[] { &chorusRateLabel, &chorusDepthLabel, &chorusMixLabel };
    juce::Slider* chorusSliders[] { &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider };
    for (int index = 0; index < 3; ++index)
    {
        auto column = chorusArea.removeFromLeft(columnWidth);
        chorusLabels[index]->setBounds(column.removeFromTop(24));
        chorusSliders[index]->setBounds(column.reduced(2, 0));
    }
    chorusEnabledButton.setBounds(chorusButtonArea.withSizeKeepingCentre(
        juce::jmin(190, chorusButtonArea.getWidth()), 32));
}
