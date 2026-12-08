#include "PluginProcessor.h"
#include "PluginEditor.h"

UniversalFXEngineAudioProcessor::UniversalFXEngineAudioProcessor()
    : juce::AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void UniversalFXEngineAudioProcessor::prepareToPlay(double, int)
{
    // DSP modules will be prepared here in the next implementation stage.
}

void UniversalFXEngineAudioProcessor::releaseResources()
{
}

bool UniversalFXEngineAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
        || input == juce::AudioChannelSet::stereo();
}

void UniversalFXEngineAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    // Stage 1 is a transparent pass-through foundation.
    // Clear only output channels that have no matching input channel.
    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();

    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* UniversalFXEngineAudioProcessor::createEditor()
{
    return new UniversalFXEngineAudioProcessorEditor(*this);
}

bool UniversalFXEngineAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String UniversalFXEngineAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool UniversalFXEngineAudioProcessor::acceptsMidi() const
{
    return false;
}

bool UniversalFXEngineAudioProcessor::producesMidi() const
{
    return false;
}

bool UniversalFXEngineAudioProcessor::isMidiEffect() const
{
    return false;
}

double UniversalFXEngineAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int UniversalFXEngineAudioProcessor::getNumPrograms()
{
    return 1;
}

int UniversalFXEngineAudioProcessor::getCurrentProgram()
{
    return 0;
}

void UniversalFXEngineAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String UniversalFXEngineAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void UniversalFXEngineAudioProcessor::changeProgramName(
    int index,
    const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void UniversalFXEngineAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    destinationData.reset();
}

void UniversalFXEngineAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UniversalFXEngineAudioProcessor();
}
