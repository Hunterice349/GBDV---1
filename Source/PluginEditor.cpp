#include "PluginEditor.h"
#include <cmath>

namespace
{
juce::Colour backgroundFor(int skin)
{
    if (skin == 1) return juce::Colour(0xff11161b);
    if (skin == 3) return juce::Colour(0xff101827);
    if (skin == 4) return juce::Colour(0xff07140f);
    return juce::Colour(0xff120b0e);
}
juce::Colour panelFor(int skin)
{
    if (skin == 1) return juce::Colour(0xff303943);
    if (skin == 3) return juce::Colour(0xff1a2940);
    if (skin == 4) return juce::Colour(0xff173329);
    return juce::Colour(0xff30191e);
}
juce::Colour accentFor(int skin, float phase)
{
    if (skin == 1) return juce::Colour(0xffc3cbd3);
    if (skin == 3) return juce::Colour::fromHSV(0.53f + 0.025f * std::sin(phase), 0.65f, 1.0f, 1.0f);
    if (skin == 4) return juce::Colour(0xff70e5ac);
    return juce::Colour(0xffff685d);
}
void styleKnob(juce::Slider& s, juce::Colour accent, juce::Colour text)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 18);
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
    currentSkin = juce::jlimit(1, 4, skin);
    animationPhase = phase;
}

void GBDVMaterialLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                                float pos, float start, float end, juce::Slider& s)
{
    const float d = static_cast<float>(juce::jmin(w, h));
    const float r = d * 0.36f;
    const float cx = x + w * 0.5f, cy = y + h * 0.43f;
    const auto accent = s.findColour(juce::Slider::rotarySliderFillColourId);
    const auto dark = currentSkin == 1 ? juce::Colour(0xff252d35) : juce::Colour(0xff17171d);
    const auto light = currentSkin == 1 ? juce::Colour(0xffc5cbd0) : juce::Colour(0xff85828a);
    g.setColour(juce::Colours::black.withAlpha(0.62f));
    g.fillEllipse(cx-r-2, cy-r+3, (r+2)*2, (r+2)*2);
    juce::Path track;
    track.addCentredArc(cx, cy, r*1.22f, r*1.22f, 0, start, end, true);
    g.setColour(accent.withAlpha(0.24f));
    g.strokePath(track, juce::PathStrokeType(3.0f));
    const float angle = start + pos * (end-start);
    juce::Path value;
    value.addCentredArc(cx, cy, r*1.22f, r*1.22f, 0, start, angle, true);
    g.setColour(accent);
    g.strokePath(value, juce::PathStrokeType(3.4f));
    g.setGradientFill(juce::ColourGradient(light, cx-r*0.55f, cy-r*0.7f,
                                           dark, cx+r*0.7f, cy+r*0.8f, true));
    g.fillEllipse(cx-r, cy-r, r*2, r*2);
    g.setColour(juce::Colours::white.withAlpha(0.25f));
    g.drawEllipse(cx-r, cy-r, r*2, r*2, 1.0f);
    g.setColour(juce::Colours::white);
    g.drawLine(cx, cy, cx+std::sin(angle)*r*0.72f, cy-std::cos(angle)*r*0.72f,
               juce::jmax(1.5f, r*0.07f));
    if (currentSkin > 2)
    {
        g.setColour(accent.withAlpha(0.10f + 0.04f*std::sin(animationPhase)));
        g.drawEllipse(cx-r-2, cy-r-2, (r+2)*2, (r+2)*2, 1.2f);
    }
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

    for (int i = 0; i < 4; ++i)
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
    for (int i = 0; i < 4; ++i)
    {
        auto* parameter = pedalboard.getSelectedParameter(i);
        mappedParameters[static_cast<std::size_t>(i)] = parameter;
        auto& label = encoderLabels[static_cast<std::size_t>(i)];
        auto& knob = encoders[static_cast<std::size_t>(i)];
        label.setText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))
                      + "  " + pedalboard.getSelectedParameterName(i), juce::dontSendNotification);
        knob.setEnabled(parameter != nullptr);
        if (parameter != nullptr && !knob.isMouseButtonDown())
            knob.setValue(parameter->getValue(), juce::dontSendNotification);
        if (parameter != nullptr)
            knob.textFromValueFunction = [parameter](double v) { return parameter->getText(static_cast<float>(v), 5); };
        else
            knob.textFromValueFunction = [](double) { return juce::String(); };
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
    const auto text = juce::Colour(0xfff2edf0);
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
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(outer.reduced(3.0f * scaleFactor), 19.0f * scaleFactor, 5.0f * scaleFactor);
    g.setColour(accent.withAlpha(0.78f));
    g.drawRoundedRectangle(outer, 22.0f * scaleFactor, 1.4f * scaleFactor);

    auto display = pedalboard.getBounds().toFloat().expanded(7.0f * scaleFactor);
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillRoundedRectangle(display.expanded(5.0f * scaleFactor), 17.0f * scaleFactor);
    g.setColour(accent.withAlpha(0.20f));
    g.drawRoundedRectangle(display.expanded(5.0f * scaleFactor), 17.0f * scaleFactor, 3.0f * scaleFactor);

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
    const int colWidth = right.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto col = right.removeFromLeft(colWidth);
        encoderLabels[static_cast<std::size_t>(i)].setBounds(col.removeFromTop(18));
        encoders[static_cast<std::size_t>(i)].setBounds(col.reduced(3, 0));
    }
    auto footer = getLocalBounds().reduced(30, 8).removeFromBottom(24);
    previousButton.setBounds(footer.removeFromLeft(90));
    footer.removeFromLeft(8);
    nextButton.setBounds(footer.removeFromLeft(90));
    statusLabel.setBounds(footer.removeFromRight(220));
}
