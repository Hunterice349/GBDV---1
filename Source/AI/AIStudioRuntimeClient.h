#pragma once

#include <JuceHeader.h>
#include <functional>

class AIStudioRuntimeClient final
{
public:
    using Completion = std::function<void(bool, juce::String)>;

    AIStudioRuntimeClient() = default;
    ~AIStudioRuntimeClient() = default;

    void analyseWavAsync(juce::File wavFile, Completion completion);

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIStudioRuntimeClient)
};
