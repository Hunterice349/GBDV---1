#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

UniversalFXEngineAudioProcessor::UniversalFXEngineAudioProcessor()
    : juce::AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    juce::PropertiesFile::Options options;
    options.applicationName = "HuntericeRecordsGBDV1";
    options.filenameSuffix = ".settings";
    options.folderName = "Hunterice Audio";
    options.osxLibrarySubFolder = "Application Support";
    uiSettingsFile = std::make_unique<juce::PropertiesFile>(options);

    uiSkinId.store(juce::jlimit(1, 4, uiSettingsFile->getIntValue("uiSkinId", 2)),
                   std::memory_order_relaxed);
    uiScalePercent.store(normaliseUiScalePercent(uiSettingsFile->getIntValue("uiScalePercent", 100)),
                         std::memory_order_relaxed);
    parameters.state.setProperty("uiSkinId", getUiSkinId(), nullptr);
    parameters.state.setProperty("uiScalePercent", getUiScalePercent(), nullptr);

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
    chorusFeedbackParameter = parameters.getRawParameterValue("chorusFeedback");
    chorusToneParameter = parameters.getRawParameterValue("chorusTone");
    chorusWidthParameter = parameters.getRawParameterValue("chorusWidth");
    chorusEnabledParameter = parameters.getRawParameterValue("chorusEnabled");
}

int UniversalFXEngineAudioProcessor::normaliseUiScalePercent(int scalePercent) noexcept
{
    constexpr int allowed[] { 50, 60, 70, 80, 90, 100 };
    auto best = allowed[0];
    auto bestDistance = std::abs(scalePercent - best);
    for (const auto candidate : allowed)
    {
        const auto distance = std::abs(scalePercent - candidate);
        if (distance < bestDistance)
        {
            best = candidate;
            bestDistance = distance;
        }
    }
    return best;
}

void UniversalFXEngineAudioProcessor::setUiSkinId(int skinId)
{
    const auto safeSkin = juce::jlimit(1, 4, skinId);
    uiSkinId.store(safeSkin, std::memory_order_relaxed);
    parameters.state.setProperty("uiSkinId", safeSkin, nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("uiSkinId", safeSkin);
        uiSettingsFile->saveIfNeeded();
    }
}

void UniversalFXEngineAudioProcessor::setUiScalePercent(int scalePercent)
{
    const auto safeScale = normaliseUiScalePercent(scalePercent);
    uiScalePercent.store(safeScale, std::memory_order_relaxed);
    parameters.state.setProperty("uiScalePercent", safeScale, nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("uiScalePercent", safeScale);
        uiSettingsFile->saveIfNeeded();
    }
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
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusFeedback", 1 }, "Chorus Feedback",
        juce::NormalisableRange<float>(0.0f, 45.0f, 0.1f), 12.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusTone", 1 }, "Chorus Tone",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 70.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "chorusWidth", 1 }, "Chorus Stereo Width",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 90.0f,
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
        chorusFeedbackParameter != nullptr ? chorusFeedbackParameter->load(std::memory_order_relaxed) * 0.01f : 0.12f,
        chorusToneParameter != nullptr ? chorusToneParameter->load(std::memory_order_relaxed) * 0.01f : 0.7f,
        chorusWidthParameter != nullptr ? chorusWidthParameter->load(std::memory_order_relaxed) * 0.01f : 0.9f,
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
        chorusFeedbackParameter != nullptr ? chorusFeedbackParameter->load(std::memory_order_relaxed) * 0.01f : 0.12f,
        chorusToneParameter != nullptr ? chorusToneParameter->load(std::memory_order_relaxed) * 0.01f : 0.7f,
        chorusWidthParameter != nullptr ? chorusWidthParameter->load(std::memory_order_relaxed) * 0.01f : 0.9f,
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
double UniversalFXEngineAudioProcessor::getTailLengthSeconds() const { return 0.65; }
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
    auto state = parameters.copyState();
    state.setProperty("uiSkinId", getUiSkinId(), nullptr);
    state.setProperty("uiScalePercent", getUiScalePercent(), nullptr);
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void UniversalFXEngineAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (!xml->hasTagName(parameters.state.getType().toString()))
            return;

        auto restoredState = juce::ValueTree::fromXml(*xml);
        const auto restoredSkin = static_cast<int>(
            restoredState.getProperty("uiSkinId", getUiSkinId()));
        const auto restoredScale = static_cast<int>(
            restoredState.getProperty("uiScalePercent", getUiScalePercent()));

        parameters.replaceState(restoredState);
        setUiSkinId(restoredSkin);
        setUiScalePercent(restoredScale);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UniversalFXEngineAudioProcessor();
}
