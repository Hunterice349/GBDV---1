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

    subheading.setText("Describe what you want to make.", juce::dontSendNotification);
    subheading.setColour(juce::Label::textColourId, secondaryText);
    subheading.setVisible(false);

    runtimeStatus.setText(
        "LOCAL AI RUNTIME  •  CHECKS WHEN YOU ANALYZE A WAV",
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
        "GBDV LOCAL AUDIO ANALYSIS\n\n"
        "Add a WAV reference file and press ANALYZE WAV. The request runs on a "
        "background worker and communicates only with the local runtime at "
        "127.0.0.1:8765. No audio is sent to a cloud service.\n\n"
        "The current runtime provides signal measurements and rule-based guidance; "
        "it is not a trained AI model yet.",
        juce::dontSendNotification);
    addAndMakeVisible(conversation);

    chatHeading.setText("CHATS", juce::dontSendNotification);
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
    savePromptButton.setButtonText("SAVE PROMPT");
    configureButton(savePromptButton);

    newChatButton.onClick = [this] { createNewChat(); };
    deleteChatButton.onClick = [this] { deleteSelectedChat(); };
    deleteAllChatsButton.onClick = [this] { deleteAllChats(); };
    addReferenceButton.onClick = [this] { chooseReferenceFiles(); };
    savePromptButton.onClick = [this] { savePromptLocally(); };

    referenceHeading.setText("FILES", juce::dontSendNotification);
    referenceHeading.setColour(juce::Label::textColourId, juce::Colour(0xffff9298));
    referenceHeading.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    addAndMakeVisible(referenceHeading);

    referenceList.setText("No files selected.", juce::dontSendNotification);
    referenceList.setColour(juce::Label::textColourId, secondaryText);
    referenceList.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(referenceList);

    promptEditor.setMultiLine(true);
    promptEditor.setReturnKeyStartsNewLine(true);
    promptEditor.setTextToShowWhenEmpty(
        "Describe what you want to create...",
        juce::Colour(0xff8f8289));
    promptEditor.setColour(juce::TextEditor::backgroundColourId, panelBackground);
    promptEditor.setColour(juce::TextEditor::textColourId, primaryText);
    promptEditor.setColour(juce::TextEditor::outlineColourId, accent);
    addAndMakeVisible(promptEditor);

    sendButton.setButtonText("ANALYZE WAV");
    sendButton.setEnabled(false);
    sendButton.setTooltip("Select a WAV file. Start the local GBDV Runtime separately to analyze it.");
    sendButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff38202a));
    sendButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa99ba1));
    sendButton.onClick = [this] { analyseSelectedWav(); };
    addAndMakeVisible(sendButton);

    refreshChatList();
}

GBDVAIStudioComponent::~GBDVAIStudioComponent() = default;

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
    runtimeStatus.setBounds(area.removeFromTop(24));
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
        referenceList.setText("No files selected.", juce::dontSendNotification);
        sendButton.setEnabled(false);
        return;
    }

    juce::String text;
    bool hasWav = false;
    for (int i = 0; i < referenceFiles.size(); ++i)
    {
        const auto& file = referenceFiles.getReference(i);
        if (i != 0)
            text << "\n";
        text << file.getFileName();
        hasWav = hasWav || file.getFileExtension().equalsIgnoreCase(".wav");
    }
    referenceList.setText(text, juce::dontSendNotification);
    sendButton.setEnabled(hasWav && !runtimeRequestInFlight);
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
    runtimeStatus.setText("LOCAL HISTORY  /  CHAT LOADED", juce::dontSendNotification);
}

void GBDVAIStudioComponent::createNewChat()
{
    currentChatFile = juce::File{};
    chatSelector.setSelectedId(0, juce::dontSendNotification);
    conversation.setText(
        "NEW LOCAL CHAT\n\nWrite a prompt below and choose SAVE PROMPT LOCALLY. "
        "Text is stored on this computer. WAV analysis is available when the "
        "local runtime is running.",
        juce::dontSendNotification);
    promptEditor.clear();
    runtimeStatus.setText("LOCAL AI RUNTIME  /  READY WHEN STARTED", juce::dontSendNotification);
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

void GBDVAIStudioComponent::analyseSelectedWav()
{
    if (runtimeRequestInFlight)
        return;

    juce::File wavFile;
    for (const auto& file : referenceFiles)
        if (file.getFileExtension().equalsIgnoreCase(".wav"))
        {
            wavFile = file;
            break;
        }

    if (!wavFile.existsAsFile())
    {
        runtimeStatus.setText("ADD A WAV FILE BEFORE ANALYSIS.", juce::dontSendNotification);
        return;
    }

    runtimeRequestInFlight = true;
    sendButton.setEnabled(false);
    runtimeStatus.setText("ANALYZING WAV ON LOCAL BACKGROUND WORKER...", juce::dontSendNotification);

    juce::Component::SafePointer<GBDVAIStudioComponent> safeThis(this);
    runtimeClient.analyseWavAsync(wavFile,
        [safeThis](bool success, juce::String response)
        {
            juce::MessageManager::callAsync(
                [safeThis, success, response = std::move(response)]() mutable
                {
                    if (safeThis != nullptr)
                        safeThis->handleRuntimeResult(success, response);
                });
        });
}

void GBDVAIStudioComponent::handleRuntimeResult(bool success, const juce::String& response)
{
    runtimeRequestInFlight = false;
    refreshReferenceList();

    if (!success)
    {
        runtimeStatus.setText("LOCAL RUNTIME ERROR  /  AUDIO ENGINE UNCHANGED", juce::dontSendNotification);
        conversation.setText(conversation.getText() + "\n\nRUNTIME ERROR\n" + response,
                             juce::dontSendNotification);
        return;
    }

    const auto parsed = juce::JSON::parse(response);
    if (parsed.isVoid() || !parsed.hasProperty("analysis"))
    {
        runtimeStatus.setText("INVALID RUNTIME RESPONSE  /  AUDIO ENGINE UNCHANGED",
                              juce::dontSendNotification);
        conversation.setText(conversation.getText() + "\n\nINVALID RUNTIME RESPONSE\n",
                             juce::dontSendNotification);
        return;
    }

    const auto analysis = parsed.getProperty("analysis", juce::var{});
    juce::String report;
    report << "\n\nLOCAL REFERENCE ANALYSIS\n";
    report << "Duration: " << analysis.getProperty("duration_seconds", 0).toString() << " s\n";
    report << "Sample rate: " << analysis.getProperty("sample_rate_hz", 0).toString() << " Hz\n";
    report << "Channels: " << analysis.getProperty("channels", 0).toString() << "\n";
    report << "Peak: " << analysis.getProperty("peak_dbfs", 0).toString() << " dBFS\n";
    report << "RMS: " << analysis.getProperty("rms_dbfs", 0).toString() << " dBFS\n";
    report << "Crest factor: " << analysis.getProperty("crest_factor_db", 0).toString() << " dB\n";

    const auto recommendations = parsed.getProperty("recommendations", juce::var{});
    if (const auto* items = recommendations.getArray())
    {
        report << "\nSTARTING-POINT RECOMMENDATIONS\n";
        for (const auto& item : *items)
            report << "• " << item.getProperty("suggestion", {}).toString()
                   << " [" << item.getProperty("confidence", {}).toString() << "]\n";
    }

    report << "\nNote: deterministic signal analysis, not trained AI inference. "
              "No plug-in parameters or DSP were changed.\n";
    conversation.setText(conversation.getText() + report, juce::dontSendNotification);
    runtimeStatus.setText("LOCAL ANALYSIS COMPLETE  /  DSP AND PRESETS UNCHANGED",
                          juce::dontSendNotification);
    saveCurrentChat();
}

void GBDVAIStudioComponent::deleteSelectedChat()
{
    const int selected = chatSelector.getSelectedId() - 1;
    if (!juce::isPositiveAndBelow(selected, chatFiles.size()))
    {
        runtimeStatus.setText("Choose a chat first.", juce::dontSendNotification);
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
        runtimeStatus.setText("No saved chats.", juce::dontSendNotification);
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

            safeThis->currentChatFile = juce::File{};
            safeThis->chatFiles.clear();
            safeThis->chatSelector.clear(juce::dontSendNotification);
            safeThis->createNewChat();
            safeThis->runtimeStatus.setText(allDeleted
                ? "ALL CHAT HISTORY DELETED. PRESETS AND PROJECTS WERE NOT CHANGED."
                : "SOME CHAT FILES COULD NOT BE DELETED.",
                juce::dontSendNotification);
        }), true);
}
