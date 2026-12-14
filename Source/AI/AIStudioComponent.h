#pragma once

#include <JuceHeader.h>
#include "AIStudioRuntimeClient.h"
#include <memory>

class GBDVAIStudioComponent final : public juce::Component
{
public:
    GBDVAIStudioComponent();
    ~GBDVAIStudioComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    juce::File getChatDirectory() const;
    void chooseReferenceFiles();
    void refreshReferenceList();
    void refreshChatList();
    void loadSelectedChat();
    void createNewChat();
    void savePromptLocally();
    void saveCurrentChat();
    void deleteSelectedChat();
    void deleteAllChats();
    void analyseSelectedWav();
    void handleRuntimeResult(bool success, const juce::String& response);

    juce::Label heading;
    juce::Label subheading;
    juce::Label runtimeStatus;
    juce::Label chatHeading;
    juce::Label referenceHeading;
    juce::Label referenceList;
    juce::ComboBox chatSelector;
    juce::TextEditor conversation;
    juce::TextEditor promptEditor;
    juce::TextButton newChatButton { "NEW CHAT" };
    juce::TextButton deleteChatButton { "DELETE CHAT" };
    juce::TextButton deleteAllChatsButton { "DELETE ALL" };
    juce::TextButton addReferenceButton { "ADD FILES" };
    juce::TextButton savePromptButton { "SAVE PROMPT LOCALLY" };
    juce::TextButton sendButton { "ANALYZE WAV" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Array<juce::File> referenceFiles;
    juce::Array<juce::File> chatFiles;
    juce::File currentChatFile;
    AIStudioRuntimeClient runtimeClient;
    bool runtimeRequestInFlight = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GBDVAIStudioComponent)
};
