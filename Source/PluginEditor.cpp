#include "PluginEditor.h"

#include <cmath>

namespace
{
const juce::Colour backgroundColour(0xff111214);
const juce::Colour panelColour(0xff242629);
const juce::Colour accentColour(0xffc16b62);
const juce::Colour textColour(0xfff0e9e3);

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

void styleLabel(juce::Label& label)
{
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, textColour);
    label.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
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

    statusLabel.setText("DRIVE SECTION  /  OVERDRIVE", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, accentColour);
    statusLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    addAndMakeVisible(statusLabel);

    driveLabel.setText("DRIVE", juce::dontSendNotification);
    toneLabel.setText("TONE", juce::dontSendNotification);
    levelLabel.setText("LEVEL", juce::dontSendNotification);
    mixLabel.setText("MIX", juce::dontSendNotification);

    for (auto* label : { &driveLabel, &toneLabel, &levelLabel, &mixLabel })
    {
        styleLabel(*label);
        addAndMakeVisible(*label);
    }

    for (auto* slider : { &driveSlider, &toneSlider, &levelSlider, &mixSlider })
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

    enabledButton.setClickingTogglesState(true);
    enabledButton.setColour(juce::ToggleButton::textColourId, textColour);
    enabledButton.setColour(juce::ToggleButton::tickColourId, accentColour);
    enabledButton.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff555052));
    addAndMakeVisible(enabledButton);

    auto& state = processor.getParameterState();
    driveAttachment = std::make_unique<SliderAttachment>(state, "drive", driveSlider);
    toneAttachment = std::make_unique<SliderAttachment>(state, "tone", toneSlider);
    levelAttachment = std::make_unique<SliderAttachment>(state, "level", levelSlider);
    mixAttachment = std::make_unique<SliderAttachment>(state, "mix", mixSlider);
    enabledAttachment = std::make_unique<ButtonAttachment>(state, "enabled", enabledButton);

    setSize(620, 360);
    setResizable(true, true);
    setResizeLimits(480, 300, 1100, 700);
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(backgroundColour);

    auto panel = getLocalBounds().toFloat().reduced(12.0f);
    graphics.setColour(panelColour);
    graphics.fillRoundedRectangle(panel, 14.0f);

    graphics.setColour(juce::Colour(0xff414449));
    graphics.drawRoundedRectangle(panel, 14.0f, 1.2f);

    auto controlPanel = panel.reduced(18.0f);
    controlPanel.removeFromTop(78.0f);
    controlPanel.removeFromBottom(42.0f);

    graphics.setColour(juce::Colour(0xff171819));
    graphics.fillRoundedRectangle(controlPanel, 9.0f);
    graphics.setColour(juce::Colour(0xff713b37));
    graphics.drawRoundedRectangle(controlPanel, 9.0f, 1.0f);

    graphics.setColour(accentColour.withAlpha(0.75f));
    graphics.fillRoundedRectangle(
        juce::Rectangle<float>(controlPanel.getX() + 16.0f,
                               controlPanel.getY() + 14.0f, 3.0f, 22.0f),
        1.5f);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(28);
    titleLabel.setBounds(area.removeFromTop(48));
    statusLabel.setBounds(area.removeFromTop(28));

    auto controls = area.reduced(8, 2);
    controls.removeFromBottom(42);
    const auto columnWidth = controls.getWidth() / 4;

    juce::Component* labels[] = { &driveLabel, &toneLabel, &levelLabel, &mixLabel };
    juce::Component* sliders[] = { &driveSlider, &toneSlider, &levelSlider, &mixSlider };

    for (int index = 0; index < 4; ++index)
    {
        auto column = controls.removeFromLeft(columnWidth);
        labels[index]->setBounds(column.removeFromTop(24));
        sliders[index]->setBounds(column.reduced(5, 0));
    }

    auto buttonArea = area.removeFromBottom(36);
    enabledButton.setBounds(buttonArea.withSizeKeepingCentre(180, 30));
}
