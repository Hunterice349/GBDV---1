#include "AIStudioComponent.h"

namespace
{
const juce::Colour panelBackground { 0xff100d11 };
const juce::Colour accent { 0xffa74759 };
const juce::Colour primaryText { 0xfff0e7eb };
const juce::Colour secondaryText { 0xffc7b9bf };
}

GBDVAIStudioComponent::GBDVAIStudioComponent()
{
    heading.setText("GBDV  /  AI STUDIO", juce::dontSendNotification);
    heading.setFont(juce::Font(juce::FontOptions(27.0f).withStyle("Bold")));
    heading.setColour(juce::Label::textColourId, juce::Colour(0xffff777d));
    addAndMakeVisible(heading);

    subheading.setText(
        "CREATE PEDALS  •  ANALYSE AUDIO  •  RESTORE IMAGES  •  BUILD PROJECTS",
        juce::dontSendNotification);
    subheading.setColour(juce::Label::textColourId, secondaryText);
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
    conversation.setColour(juce::TextEditor::backgroundColourId, panelBackground);
    conversation.setColour(juce::TextEditor::textColourId, primaryText);
    conversation.setColour(juce::TextEditor::outlineColourId, accent);
    conversation.setText(
        "WELCOME TO GBDV AI STUDIO\n\n"
        "Your AI workspace lives inside the plug-in. Local chat history is stored "
        "on this computer and is separate from presets and pedalboard projects.\n\n"
        "The local AI runtime is not connected in this build. You can save prompts "
        "and reference files locally, but this version does not generate AI replies "
        "or contact a cloud service. Audio processing remains independent.",
        juce::dontSendNotification);
    addAndMakeVisible(conversation);

    chatHeading.setText("LOCAL CHAT HISTORY", juce::dontSendNotification);
    chatHeading.setColour(juce::Label::textColourId, juce::Colour(0xffff9298));
    chatHeading.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(chatHeading);

    chatSelector.setTextWhenNothingSelected("Select saved chat");
    chatSelector.setColour(juce::ComboBox::backgroundColourId, panelBackground);
    chatSelector.setColour(juce::ComboBox::textColourId, primaryText);
    chatSelector.setColour(juce::ComboBox::outlineColourId, accent);
    chatSelector.onChange = [this] { loadSelectedChat(); };
    addAndMakeVisible(chatSelector);

    auto configureButton = [this](juce::TextButton& button)
    {
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38202a));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff67313d));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffdfe3));
        addAndMakeVisible(button);
    };

    configureButton(newChatButton);
    configureButton(deleteChatButton);
    configureButton(deleteAllChatsButton);
    configureButton(addReferenceButton);
    configureButton(savePromptButton);

    newChatButton.onClick = [this] { createNewChat(); };
    deleteChatButton.onClick = [this] { deleteSelectedChat(); };
    deleteAllChatsButton.onClick = [this] { deleteAllChats(); };
    addReferenceButton.onClick = [this] { chooseReferenceFiles(); };
    savePromptButton.onClick = [this] { savePromptLocally(); };

    referenceHeading.setText("REFERENCE FILES", juce::dontSendNotification);
    referenceHeading.setColour(juce::Label::textColourId, juce::Colour(0xffff9298));
    referenceHeading.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(referenceHeading);

    referenceList.setText("No reference files selected.", juce::dontSendNotification);
    referenceList.setColour(juce::Label::textColourId, secondaryText);
    referenceList.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(referenceList);

    promptEditor.setMultiLine(true);
    promptEditor.setReturnKeyStartsNewLine(true);
    promptEditor.setTextToShowWhenEmpty(
        "Describe the pedal, sound, image or project you want to create...",
        juce::Colour(0xff8f8289));
    promptEditor.setColour(juce::TextEditor::backgroundColourId, panelBackground);
    promptEditor.setColour(juce::TextEditor::textColourId, primaryText);
    promptEditor.setColour(juce::TextEditor::outlineColourId, accent);
    addAndMakeVisible(promptEditor);

    sendButton.setEnabled(false);
    sendButton.setTooltip("Available after a local AI runtime is installed and connected.");
    sendButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38202a));
    sendButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa99ba1));
    addAndMakeVisible(sendButton);

    refreshChatList();
}

juce::File GBDVAIStudioComponent::getChatDirectory() const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Hunterice Records")
        .getChildFile("GBDV-1")
        .getChildFile("AIStudio")
        .getChildFile("Chats");
}

void GBDVAIStudioComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b090c));
    g.fillRoundedRectangle(bounds, 14.0f);

    auto panel = bounds.reduced(2.0f);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff24151c), panel.getTopLeft(),
        panelBackground, panel.getBottomRight(), false));
    g.fillRoundedRectangle(panel, 13.0f);

    g.setColour(accent.withAlpha(0.72f));
    g.drawRoundedRectangle(panel, 13.0f, 1.2f);

    auto separator = panel.reduced(22.0f);
    separator.removeFromTop(88.0f);
    g.setColour(accent.withAlpha(0.32f));
    g.drawHorizontalLine(110, separator.getX(), separator.getRight());
}

void GBDVAIStudioComponent::resized()
{
    auto area = getLocalBounds().reduced(22);
    heading.setBounds(area.removeFromTop(38));
    subheading.setBounds(area.removeFromTop(25));
    runtimeStatus.setBounds(area.removeFromTop(28));
    area.removeFromTop(10);

    auto sidebar = area.removeFromRight(juce::jmax(205, area.getWidth() / 4));
    sidebar.removeFromTop(2);
    chatHeading.setBounds(sidebar.removeFromTop(23));
    chatSelector.setBounds(sidebar.removeFromTop(34));
    sidebar.removeFromTop(5);

    auto chatButtons = sidebar.removeFromTop(30);
    newChatButton.setBounds(chatButtons.removeFromLeft(chatButtons.getWidth() / 2).reduced(1));
    deleteChatButton.setBounds(chatButtons.reduced(1));
    deleteAllChatsButton.setBounds(sidebar.removeFromTop(29).reduced(1, 2));
    sidebar.removeFromTop(12);

    referenceHeading.setBounds(sidebar.removeFromTop(23));
    addReferenceButton.setBounds(sidebar.removeFromTop(34).reduced(0, 2));
    sidebar.removeFromTop(6);
    referenceList.setBounds(sidebar);

    area.removeFromRight(18);
    auto promptArea = area.removeFromBottom(juce::jmax(126, area.getHeight() / 4));
    promptEditor.setBounds(promptArea.removeFromTop(promptArea.getHeight() - 42));
    promptArea.removeFromTop(5);
    auto promptButtons = promptArea;
    savePromptButton.setBounds(promptButtons.removeFromLeft(190).reduced(0, 2));
    sendButton.setBounds(promptButtons.removeFromRight(170).reduced(0, 2));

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

void GBDVAIStudioComponent::refreshChatList()
{
    chatFiles.clear();
    chatSelector.clear(juce::dontSendNotification);

    const auto directory = getChatDirectory();
    if (directory.isDirectory())
        directory.findChildFiles(chatFiles, juce::File::findFiles, false, "*.txt");

    for (int i = 0; i < chatFiles.size(); ++i)
        chatSelector.addItem(chatFiles.getReference(i).getFileNameWithoutExtension(), i + 1);

    if (currentChatFile.existsAsFile())
    {
        for (int i = 0; i < chatFiles.size(); ++i)
            if (chatFiles.getReference(i) == currentChatFile)
            {
                chatSelector.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
    }
}

void GBDVAIStudioComponent::loadSelectedChat()
{
    const int selected = chatSelector.getSelectedId() - 1;
    if (!juce::isPositiveAndBelow(selected, chatFiles.size()))
        return;

    currentChatFile = chatFiles.getReference(selected);
    conversation.setText(currentChatFile.loadFileAsString(), juce::dontSendNotification);
    runtimeStatus.setText(
        "LOCAL HISTORY  /  CHAT LOADED  —  AI RUNTIME NOT CONNECTED",
        juce::dontSendNotification);
}

void GBDVAIStudioComponent::createNewChat()
{
    currentChatFile = {};
    chatSelector.setSelectedId(0, juce::dontSendNotification);
    conversation.setText(
        "NEW LOCAL CHAT\n\nWrite a prompt below and choose SAVE PROMPT LOCALLY. "
        "The text will be stored on this computer. AI generation remains unavailable "
        "until a local runtime is connected.",
        juce::dontSendNotification);
    promptEditor.clear();
    runtimeStatus.setText(
        "LOCAL AI RUNTIME  /  NOT CONNECTED  —  NEW CHAT READY",
        juce::dontSendNotification);
}

void GBDVAIStudioComponent::savePromptLocally()
{
    const auto prompt = promptEditor.getText().trim();
    if (prompt.isEmpty())
    {
        runtimeStatus.setText("WRITE A PROMPT BEFORE SAVING.", juce::dontSendNotification);
        return;
    }

    if (currentChatFile.getFullPathName().isEmpty())
    {
        auto directory = getChatDirectory();
        if (!directory.createDirectory().wasOk())
        {
            runtimeStatus.setText("COULD NOT CREATE LOCAL CHAT FOLDER.", juce::dontSendNotification);
            return;
        }

        const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S");
        const auto suffix = juce::Uuid().toString().substring(0, 8);
        currentChatFile = directory.getChildFile("chat_" + stamp + "_" + suffix + ".txt");
    }

    auto transcript = conversation.getText();
    if (transcript.isNotEmpty())
        transcript << "\n\n";
    transcript << "YOU\n" << prompt << "\n";
    if (!currentChatFile.replaceWithText(transcript))
    {
        runtimeStatus.setText("COULD NOT SAVE CHAT TO LOCAL STORAGE.", juce::dontSendNotification);
        return;
    }

    conversation.setText(transcript, juce::dontSendNotification);
    promptEditor.clear();
    refreshChatList();
    runtimeStatus.setText(
        "PROMPT SAVED ON THIS COMPUTER  /  NO CLOUD REQUEST WAS MADE",
        juce::dontSendNotification);
}

void GBDVAIStudioComponent::saveCurrentChat()
{
    if (currentChatFile.existsAsFile())
        currentChatFile.replaceWithText(conversation.getText());
}

void GBDVAIStudioComponent::deleteSelectedChat()
{
    const int selected = chatSelector.getSelectedId() - 1;
    if (!juce::isPositiveAndBelow(selected, chatFiles.size()))
    {
        runtimeStatus.setText("SELECT A SAVED CHAT FIRST.", juce::dontSendNotification);
        return;
    }

    auto* alert = new juce::AlertWindow(
        "Delete chat",
        "This deletes only the selected AI chat history. Presets and pedalboard projects are untouched.",
        juce::AlertWindow::WarningIcon);
    alert->addButton("Delete", 1);
    alert->addButton("Cancel", 0);
    juce::Component::SafePointer<GBDVAIStudioComponent> safeThis(this);
    alert->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis, selected](int result)
        {
            if (safeThis == nullptr || result != 1
                || !juce::isPositiveAndBelow(selected, safeThis->chatFiles.size()))
                return;

            const auto file = safeThis->chatFiles.getReference(selected);
            if (file.deleteFile())
            {
                if (file == safeThis->currentChatFile)
                    safeThis->createNewChat();
                safeThis->refreshChatList();
                safeThis->runtimeStatus.setText(
                    "SELECTED CHAT DELETED. PROJECTS AND PRESETS WERE NOT CHANGED.",
                    juce::dontSendNotification);
            }
            else
            {
                safeThis->runtimeStatus.setText(
                    "COULD NOT DELETE THE SELECTED CHAT.", juce::dontSendNotification);
            }
        }), true);
}

void GBDVAIStudioComponent::deleteAllChats()
{
    if (chatFiles.isEmpty())
    {
        runtimeStatus.setText("THERE ARE NO SAVED CHATS TO DELETE.", juce::dontSendNotification);
        return;
    }

    auto* alert = new juce::AlertWindow(
        "Delete all chats",
        "This permanently deletes all AI chat history in this folder. Presets and pedalboard projects are untouched.",
        juce::AlertWindow::WarningIcon);
    alert->addButton("Delete all", 1);
    alert->addButton("Cancel", 0);
    juce::Component::SafePointer<GBDVAIStudioComponent> safeThis(this);
    alert->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis](int result)
        {
            if (safeThis == nullptr || result != 1)
                return;

            bool allDeleted = true;
            for (const auto& file : safeThis->chatFiles)
                if (file.existsAsFile() && !file.deleteFile())
                    allDeleted = false;

            safeThis->currentChatFile = {};
            safeThis->chatFiles.clear();
            safeThis->chatSelector.clear(juce::dontSendNotification);
            safeThis->createNewChat();
            safeThis->runtimeStatus.setText(allDeleted
                ? "ALL CHAT HISTORY DELETED. PRESETS AND PROJECTS WERE NOT CHANGED."
                : "SOME CHAT FILES COULD NOT BE DELETED.",
                juce::dontSendNotification);
        }), true);
}
