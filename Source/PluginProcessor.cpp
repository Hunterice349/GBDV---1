#include "PluginProcessor.h"
#include "PluginEditor.h"

UniversalFXEngineAudioProcessor::UniversalFXEngineAudioProcessor()
    : juce::AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    driveParameter = parameters.getRawParameterValue("drive");
    toneParameter = parameters.getRawParameterValue("tone");
    levelParameter = parameters.getRawParameterValue("level");
    mixParameter = parameters.getRawParameterValue("mix");
    enabledParameter = parameters.getRawParameterValue("enabled");

    fuzzDriveParameter = parameters.getRawParameterValue("fuzzDrive");
    fuzzToneParameter = parameters.getRawParameterValue("fuzzTone");
    fuzzLevelParameter = parameters.getRawParameterValue("fuzzLevel");
    fuzzMixParameter = parameters.getRawParameterValue("fuzzMix");
    fuzzEnabledParameter = parameters.getRawParameterValue("fuzzEnabled");

    chorusRateParameter = parameters.getRawParameterValue("chorusRate");
    chorusDepthParameter = parameters.getRawParameterValue("chorusDepth");
    chorusMixParameter = parameters.getRawParameterValue("chorusMix");
    chorusEnabledParameter = parameters.getRawParameterValue("chorusEnabled");
}

juce::AudioProcessorValueTreeState::ParameterLayout
UniversalFXEngineAudioProcessor::createParameterLayout()
{
    using FloatParameter = juce::AudioParameterFloat;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float>(0.0f, 36.0f, 0.01f), 12.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "tone", 1 }, "Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.65f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "level", 1 }, "Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "mix", 1 },
        "Mix", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "enabled", 1 }, "Overdrive Enabled", true));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzDrive", 1 }, "Fuzz Drive",
        juce::NormalisableRange<float>(0.0f, 48.0f, 0.01f), 24.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzTone", 1 }, "Fuzz Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzLevel", 1 }, "Fuzz Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzMix", 1 },
        "Fuzz Mix", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "fuzzEnabled", 1 }, "Fuzz Enabled", false));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusRate", 1 }, "Chorus Rate",
        juce::NormalisableRange<float>(0.05f, 5.0f, 0.01f), 0.8f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusDepth", 1 }, "Chorus Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusMix", 1 }, "Chorus Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "chorusEnabled", 1 }, "Chorus Enabled", false));

    return layout;
}

void UniversalFXEngineAudioProcessor::prepareToPlay(
    double sampleRate,
    int maximumExpectedSamplesPerBlock)
{
    juce::ignoreUnused(maximumExpectedSamplesPerBlock);
    overdrive.prepare(sampleRate, getTotalNumOutputChannels());
    fuzz.prepare(sampleRate, getTotalNumOutputChannels());
    chorus.prepare(sampleRate, getTotalNumOutputChannels());

    const ufx::OverdriveDSP::Parameters od {
        driveParameter != nullptr ? driveParameter->load(std::memory_order_relaxed) : 12.0f,
        toneParameter != nullptr ? toneParameter->load(std::memory_order_relaxed) : 0.65f,
        levelParameter != nullptr ? levelParameter->load(std::memory_order_relaxed) : 0.0f,
        mixParameter != nullptr ? mixParameter->load(std::memory_order_relaxed) * 0.01f : 1.0f,
        enabledParameter == nullptr || enabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    overdrive.setParameters(od);

    const ufx::FuzzDSP::Parameters fuzzParams {
        fuzzDriveParameter != nullptr ? fuzzDriveParameter->load(std::memory_order_relaxed) : 24.0f,
        fuzzToneParameter != nullptr ? fuzzToneParameter->load(std::memory_order_relaxed) : 0.55f,
        fuzzLevelParameter != nullptr ? fuzzLevelParameter->load(std::memory_order_relaxed) : 0.0f,
        fuzzMixParameter != nullptr ? fuzzMixParameter->load(std::memory_order_relaxed) * 0.01f : 1.0f,
        fuzzEnabledParameter != nullptr && fuzzEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    fuzz.setParameters(fuzzParams);

    const ufx::ChorusDSP::Parameters chorusParams {
        chorusRateParameter != nullptr ? chorusRateParameter->load(std::memory_order_relaxed) : 0.8f,
        chorusDepthParameter != nullptr ? chorusDepthParameter->load(std::memory_order_relaxed) * 0.01f : 0.5f,
        chorusMixParameter != nullptr ? chorusMixParameter->load(std::memory_order_relaxed) * 0.01f : 0.35f,
        chorusEnabledParameter != nullptr && chorusEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    chorus.setParameters(chorusParams);
}

void UniversalFXEngineAudioProcessor::releaseResources()
{
    overdrive.reset();
    fuzz.reset();
    chorus.reset();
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

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    const ufx::OverdriveDSP::Parameters od {
        driveParameter != nullptr ? driveParameter->load(std::memory_order_relaxed) : 12.0f,
        toneParameter != nullptr ? toneParameter->load(std::memory_order_relaxed) : 0.65f,
        levelParameter != nullptr ? levelParameter->load(std::memory_order_relaxed) : 0.0f,
        mixParameter != nullptr ? mixParameter->load(std::memory_order_relaxed) * 0.01f : 1.0f,
        enabledParameter == nullptr || enabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    overdrive.setParameters(od);

    const ufx::FuzzDSP::Parameters fuzzParams {
        fuzzDriveParameter != nullptr ? fuzzDriveParameter->load(std::memory_order_relaxed) : 24.0f,
        fuzzToneParameter != nullptr ? fuzzToneParameter->load(std::memory_order_relaxed) : 0.55f,
        fuzzLevelParameter != nullptr ? fuzzLevelParameter->load(std::memory_order_relaxed) : 0.0f,
        fuzzMixParameter != nullptr ? fuzzMixParameter->load(std::memory_order_relaxed) * 0.01f : 1.0f,
        fuzzEnabledParameter != nullptr && fuzzEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    fuzz.setParameters(fuzzParams);

    const ufx::ChorusDSP::Parameters chorusParams {
        chorusRateParameter != nullptr ? chorusRateParameter->load(std::memory_order_relaxed) : 0.8f,
        chorusDepthParameter != nullptr ? chorusDepthParameter->load(std::memory_order_relaxed) * 0.01f : 0.5f,
        chorusMixParameter != nullptr ? chorusMixParameter->load(std::memory_order_relaxed) * 0.01f : 0.35f,
        chorusEnabledParameter != nullptr && chorusEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    chorus.setParameters(chorusParams);

    const auto channelCount = juce::jmin(buffer.getNumChannels(), 2);
    auto* const* channelData = buffer.getArrayOfWritePointers();
    overdrive.processBlock(channelData, channelCount, buffer.getNumSamples());
    fuzz.processBlock(channelData, channelCount, buffer.getNumSamples());
    chorus.processBlock(channelData, channelCount, buffer.getNumSamples());
}

juce::AudioProcessorEditor* UniversalFXEngineAudioProcessor::createEditor()
{
    return new UniversalFXEngineAudioProcessorEditor(*this);
}

bool UniversalFXEngineAudioProcessor::hasEditor() const { return true; }
const juce::String UniversalFXEngineAudioProcessor::getName() const { return JucePlugin_Name; }
bool UniversalFXEngineAudioProcessor::acceptsMidi() const { return false; }
bool UniversalFXEngineAudioProcessor::producesMidi() const { return false; }
bool UniversalFXEngineAudioProcessor::isMidiEffect() const { return false; }
double UniversalFXEngineAudioProcessor::getTailLengthSeconds() const { return 0.05; }
int UniversalFXEngineAudioProcessor::getNumPrograms() { return 1; }
int UniversalFXEngineAudioProcessor::getCurrentProgram() { return 0; }
void UniversalFXEngineAudioProcessor::setCurrentProgram(int index) { juce::ignoreUnused(index); }
const juce::String UniversalFXEngineAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}
void UniversalFXEngineAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}
void UniversalFXEngineAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    const auto state = parameters.copyState();
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}
void UniversalFXEngineAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(parameters.state.getType().toString()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UniversalFXEngineAudioProcessor();
}
