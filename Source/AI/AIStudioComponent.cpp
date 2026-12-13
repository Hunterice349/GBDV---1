#include "AI/AIStudioComponent.h"

GBDVAIStudioComponent::GBDVAIStudioComponent()
{
    heading.setText("GBDV  /  AI STUDIO", juce::dontSendNotification);
    heading.setFont(juce::Font(juce::FontOptions(27.0f).withStyle("Bold")));
    heading.setColour(juce::Label::textColourId, juce::Colour(0xffff777d));
    addAndMakeVisible(heading);

    subheading.setText(
        "CREATE PEDALS  •  ANALYSE AUDIO  •  RESTORE IMAGES  •  BUILD PROJECTS",
        juce::dontSendNotification);
    subheading.setColour(juce::Label::textColourId, juce::Colour(0xffc7b9bf));
    addAndMakeVisible(subheading);

    runtimeStatus.setText(
        "LOCAL AI RUNTIME  /  NOT CONNECTED  —  AUDIO ENGINE RUNS INDEPENDENTLY",
        juce::dontSendNotification);
    runtimeStatus.setColour(juce::Label::textColourId, juce::Colour(0xffffbd72));
    runtimeStatus.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    addAndMakeVisible(runtimeStatus);

    conversation.setMultiLine(true);
    conversation.setReadOnly(true);
    conversation.setScrollbarsShown(true);
    conversation.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff100d11));
    conversation.setColour(juce::TextEditor::textColourId, juce::Colour(0xffe9e1e5));
    conversation.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff67313d));
    conversation.setText(
        "WELCOME TO GBDV AI STUDIO\n\n"
        "This workspace is embedded in the audio plug-in. The pedalboard and audio "
        "processing remain available independently of AI tasks.\n\n"
        "The local AI runtime is not installed or connected in this build yet. "
        "Prompts are therefore not submitted and no cloud service is contacted.\n\n"
        "The next integration stage will connect local language, image, audio and "
        "project tools through an isolated background service.");
    addAndMakeVisible(conversation);

    referenceHeading.setText("REFERENCE FILES", juce::dontSendNotification);
    referenceHeading.setColour(juce::Label::textColourId, juce::Colour(0xffff9298));
    referenceHeading.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(referenceHeading);

    referenceList.setText("No reference files selected.", juce::dontSendNotification);
    referenceList.setColour(juce::Label::textColourId, juce::Colour(0xffc7b9bf));
    referenceList.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(referenceList);

    promptEditor.setMultiLine(true);
    promptEditor.setReturnKeyStartsNewLine(true);
    promptEditor.setTextToShowWhenEmpty(
        "Describe the pedal, sound, image or project you want to create...",
        juce::Colour(0xff8f8289));
    promptEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff100d11));
    promptEditor.setColour(juce::TextEditor::textColourId, juce::Colour(0xfff4edf0));
    promptEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff67313d));
    addAndMakeVisible(promptEditor);

    addReferenceButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38202a));
    addReferenceButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffdfe3));
    addReferenceButton.onClick = [this] { chooseReferenceFiles(); };
    addAndMakeVisible(addReferenceButton);

    sendButton.setEnabled(false);
    sendButton.setTooltip("Available after a local AI runtime is installed and connected.");
    sendButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38202a));
    sendButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa99ba1));
    addAndMakeVisible(sendButton);

    closeHintButton.setVisible(false);
}

void GBDVAIStudioComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b090c));
    g.fillRoundedRectangle(bounds, 14.0f);

    auto panel = bounds.reduced(2.0f);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff24151c), panel.getTopLeft(),
        juce::Colour(0xff100d11), panel.getBottomRight(), false));
    g.fillRoundedRectangle(panel, 13.0f);

    g.setColour(juce::Colour(0xffa74759).withAlpha(0.72f));
    g.drawRoundedRectangle(panel, 13.0f, 1.2f);

    auto separator = panel.reduced(22.0f);
    separator.removeFromTop(88.0f);
    g.setColour(juce::Colour(0xffa74759).withAlpha(0.32f));
    g.drawHorizontalLine(110.0f, separator.getX(), separator.getRight());
}

void GBDVAIStudioComponent::resized()
{
    auto area = getLocalBounds().reduced(22);
    heading.setBounds(area.removeFromTop(38));
    subheading.setBounds(area.removeFromTop(25));
    runtimeStatus.setBounds(area.removeFromTop(28));
    area.removeFromTop(10);

    auto references = area.removeFromRight(juce::jmax(190, area.getWidth() / 4));
    references.removeFromTop(2);
    referenceHeading.setBounds(references.removeFromTop(24));
    addReferenceButton.setBounds(references.removeFromTop(36).reduced(0, 3));
    references.removeFromTop(8);
    referenceList.setBounds(references);

    area.removeFromRight(18);
    auto promptArea = area.removeFromBottom(juce::jmax(112, area.getHeight() / 4));
    promptEditor.setBounds(promptArea.removeFromTop(promptArea.getHeight() - 42));
    promptArea.removeFromTop(6);
    sendButton.setBounds(promptArea.removeFromRight(170).reduced(0, 2));

    conversation.setBounds(area);
}

void GBDVAIStudioComponent::chooseReferenceFiles()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select reference images, audio or project files",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*");

    juce::Component::SafePointer<GBDVAIStudioComponent> safeThis(this);
    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode
            | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::canSelectMultipleItems,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto selected = chooser.getResults();
            for (const auto& file : selected)
                if (file.existsAsFile() && !safeThis->referenceFiles.contains(file))
                    safeThis->referenceFiles.add(file);

            safeThis->refreshReferenceList();
        });
}

void GBDVAIStudioComponent::refreshReferenceList()
{
    if (referenceFiles.isEmpty())
    {
        referenceList.setText("No reference files selected.", juce::dontSendNotification);
        return;
    }

    juce::String text;
    for (int i = 0; i < referenceFiles.size(); ++i)
    {
        if (i != 0)
            text << "\n";
        text << referenceFiles.getReference(i).getFileName();
    }
    referenceList.setText(text, juce::dontSendNotification);
}
