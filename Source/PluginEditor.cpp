#include "PluginEditor.h"

UniversalFXEngineAudioProcessorEditor::UniversalFXEngineAudioProcessorEditor(
    UniversalFXEngineAudioProcessor& processor)
    : juce::AudioProcessorEditor(processor)
{
    titleLabel.setText("HUNTERICE RECORDS - GBDV-1", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff0e9e3));
    titleLabel.setFont(juce::Font(juce::FontOptions(25.0f).withStyle("Bold")));
    addAndMakeVisible(titleLabel);

    statusLabel.setText("HUNTERICE RECORDS  /  GBDV-1", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc16b62));
    statusLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    addAndMakeVisible(statusLabel);

    setSize(620, 360);
    setResizable(true, true);
    setResizeLimits(480, 280, 1100, 700);
}

void UniversalFXEngineAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(juce::Colour(0xff111214));

    auto panel = getLocalBounds().toFloat().reduced(12.0f);
    graphics.setColour(juce::Colour(0xff242629));
    graphics.fillRoundedRectangle(panel, 14.0f);

    graphics.setColour(juce::Colour(0xff414449));
    graphics.drawRoundedRectangle(panel, 14.0f, 1.2f);

    auto display = panel.reduced(22.0f);
    display.removeFromTop(78.0f);
    display.removeFromBottom(62.0f);

    graphics.setColour(juce::Colour(0xff090a0b));
    graphics.fillRoundedRectangle(display, 9.0f);
    graphics.setColour(juce::Colour(0xff713b37));
    graphics.drawRoundedRectangle(display, 9.0f, 1.0f);

    graphics.setColour(juce::Colour(0xffd06b5e));
    graphics.fillRoundedRectangle(
        juce::Rectangle<float>(display.getX() + 18.0f, display.getY() + 18.0f, 3.0f, 24.0f),
        1.5f);
}

void UniversalFXEngineAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    titleLabel.setBounds(area.removeFromTop(56));
    area.removeFromTop(22);
    statusLabel.setBounds(area.removeFromBottom(38));
}
