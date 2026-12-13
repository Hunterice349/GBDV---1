#pragma once

#include <JuceHeader.h>
#include <memory>

class GBDVAIStudioComponent final : public juce::Component
{
public:
    GBDVAIStudioComponent();
    ~GBDVAIStudioComponent() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void chooseReferenceFiles();
    void refreshReferenceList();

    juce::Label heading;
    juce::Label subheading;
    juce::Label runtimeStatus;
    juce::Label referenceHeading;
    juce::Label referenceList;
    juce::TextEditor conversation;
    juce::TextEditor promptEditor;
    juce::TextButton addReferenceButton { "ADD FILES" };
    juce::TextButton sendButton { "SEND TO LOCAL AI" };
    juce::TextButton closeHintButton { "AI WORKSPACE" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Array<juce::File> referenceFiles;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GBDVAIStudioComponent)
};
