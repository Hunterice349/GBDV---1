#include "PluginEditor.h"

#include <cmath>

namespace
{
const juce::Colour backgroundColour(0xff111214);
const juce::Colour panelColour(0xff242629);
const juce::Colour accentColour(0xffc16b62);
const juce::Colour textColour(0xfff0e9e3);
const juce::Colour mutedColour(0xff9b9290);

void styleRotarySlider(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff4a4140));
    slider.setColour(juce::Slider::thumbColourId, textColour);
    slider.setColour(juce::Slider::textBoxTextColourId, textColour);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff171819));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff454044));
}

void styleLabel(juce::Label& label, float fontSize = 12.0f)
{
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, textColour);
    label.setFont(juce::Font(juce::FontOptions(fontSize).withStyle("Bold")));
}

void styleToggle(juce::ToggleButton& button)
{
    button.setClickingTogglesState(true);
    button.setColour(juce::ToggleButton::textColourId, textColour);
    button.setColour(juce::ToggleButton::tickColourId, accentColour);
    button.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff555052));
}
} // namespace

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(
    UniversalFXEngineAudioProcessor& processor)
    : juce::AudioProcessorEditor(processor)
{
    titleLabel.setText("HUNTERICE RECORDS - GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, textColour);
    titleLabel.setFont(juce::Font(juce::FontOptions(23.0f).withStyle("Bold")));
    addAndMakeVisible(titleLabel);

    overdriveHeader.setText("01  /  OVERDRIVE", juce::dontSendNotification);
    fuzzHeader.setText("02  /  FUZZ", juce::dontSendNotification);
    for (auto* header : { &overdriveHeader, &fuzzHeader })
    {
        styleLabel(*header, 14.0f);
        header->setColour(juce::Label::textColourId, accentColour);
        addAndMakeVisible(*header);
    }

    driveLabel.setText("DRIVE", juce::dontSendNotification);
    toneLabel.setText("TONE", juce::dontSendNotification);
    levelLabel.setText("LEVEL", juce::dontSendNotification);
    mixLabel.setText("MIX", juce::dontSendNotification);

    fuzzDriveLabel.setText("DRIVE", juce::dontSendNotification);
    fuzzToneLabel.setText("TONE", juce::dontSendNotification);
    fuzzLevelLabel.setText("LEVEL", juce::dontSendNotification);
    fuzzMixLabel.setText("MIX", juce::dontSendNotification);

    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel,
                         &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel })
    {
        styleLabel(*label);
        addAndMakeVisible(*label);
    }

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider,
                          &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider })
    {
        styleRotarySlider(*slider);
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

    styleToggle(enabledButton);
    styleToggle(fuzzEnabledButton);
    addAndMakeVisible(enabledButton);
    addAndMakeVisible(fuzzEnabledButton);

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
    fuzzEnabledAttachment = std::make_unique<ButtonAttachment>(
        state, "fuzzEnabled", fuzzEnabledButton);

    setSize(980, 540);
    setResizable(true, true);
    setResizeLimits(760, 440, 1400, 900);
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(backgroundColour);

    auto outer = getLocalBounds().toFloat().reduced(12.0f);
    graphics.setColour(panelColour);
    graphics.fillRoundedRectangle(outer, 14.0f);
    graphics.setColour(juce::Colour(0xff414449));
    graphics.drawRoundedRectangle(outer, 14.0f, 1.2f);

    auto sections = outer.reduced(18.0f);
    sections.removeFromTop(64.0f);
    sections.removeFromBottom(12.0f);

    const auto sectionWidth = (sections.getWidth() - 12.0f) * 0.5f;
    auto overdrivePanel = juce::Rectangle<float>(
        sections.getX(), sections.getY(), sectionWidth, sections.getHeight());
    auto fuzzPanel = juce::Rectangle<float>(
        sections.getX() + sectionWidth + 12.0f, sections.getY(),
        sectionWidth, sections.getHeight());

    for (const auto& panel : { overdrivePanel, fuzzPanel })
    {
        graphics.setColour(juce::Colour(0xff171819));
        graphics.fillRoundedRectangle(panel, 10.0f);
        graphics.setColour(juce::Colour(0xff713b37));
        graphics.drawRoundedRectangle(panel, 10.0f, 1.0f);
        graphics.setColour(accentColour.withAlpha(0.75f));
        graphics.fillRoundedRectangle(
            juce::Rectangle<float>(panel.getX() + 14.0f, panel.getY() + 12.0f, 3.0f, 24.0f),
            1.5f);
    }

    graphics.setColour(mutedColour);
    graphics.setFont(juce::Font(juce::FontOptions(10.0f)));
    graphics.drawFittedText(
        "SERIAL SIGNAL PATH  /  OVERDRIVE > FUZZ",
        outer.toNearestInt().removeFromBottom(18),
        juce::Justification::centred, 1);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(28);
    titleLabel.setBounds(area.removeFromTop(48));
    area.removeFromTop(10);

    const auto gap = 18;
    const auto sectionWidth = (area.getWidth() - gap) / 2;
    auto overdriveArea = area.removeFromLeft(sectionWidth).reduced(12, 8);
    area.removeFromLeft(gap);
    auto fuzzArea = area.reduced(12, 8);

    overdriveHeader.setBounds(overdriveArea.removeFromTop(34));
    fuzzHeader.setBounds(fuzzArea.removeFromTop(34));

    const auto configureControls = [](juce::Rectangle<int> section,
                                      juce::Label* labels[],
                                      juce::Slider* sliders[],
                                      juce::ToggleButton& button)
    {
        auto buttonArea = section.removeFromBottom(42);
        section.removeFromTop(8);
        const auto columnWidth = section.getWidth() / 4;

        for (int index = 0; index < 4; ++index)
        {
            auto column = section.removeFromLeft(columnWidth);
            labels[index]->setBounds(column.removeFromTop(24));
            sliders[index]->setBounds(column.reduced(3, 0));
        }

        button.setBounds(buttonArea.withSizeKeepingCentre(
            juce::jmin(190, buttonArea.getWidth()), 32));
    };

    juce::Label* overdriveLabels[] = {
        &driveLabel, &toneLabel, &levelLabel, &mixLabel
    };
    juce::Slider* overdriveSliders[] = {
        &driveSlider, &toneSlider, &levelSlider, &mixSlider
    };
    juce::Label* fuzzLabels[] = {
        &fuzzDriveLabel, &fuzzToneLabel, &fuzzLevelLabel, &fuzzMixLabel
    };
    juce::Slider* fuzzSliders[] = {
        &fuzzDriveSlider, &fuzzToneSlider, &fuzzLevelSlider, &fuzzMixSlider
    };

    configureControls(overdriveArea, overdriveLabels, overdriveSliders, enabledButton);
    configureControls(fuzzArea, fuzzLabels, fuzzSliders, fuzzEnabledButton);
}
