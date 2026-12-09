#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <memory>

#include "FX/OverdriveDSP.h"
#include "FX/FuzzDSP.h"
#include "FX/ChorusDSP.h"
#include "FX/HardClipDSP.h"

class UniversalFXEngineAudioProcessor final : public juce::AudioProcessor
{
public:
    UniversalFXEngineAudioProcessor();
    ~UniversalFXEngineAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getParameterState() noexcept { return parameters; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    int getUiSkinId() const noexcept { return uiSkinId.load(std::memory_order_relaxed); }
    int getUiScalePercent() const noexcept { return uiScalePercent.load(std::memory_order_relaxed); }
    void setUiSkinId(int skinId);
    void setUiScalePercent(int scalePercent);

    std::array<int, 4> getEffectOrder() const noexcept;
    void setEffectOrder(const std::array<int, 4>& order);
    bool isEffectInChain(int effectIndex) const noexcept;
    void setEffectInChain(int effectIndex, bool active);
    int getPedalColorId(int effectIndex) const noexcept;
    void setPedalColorId(int effectIndex, int colorId);

private:
    static int normaliseUiScalePercent(int scalePercent) noexcept;

    juce::AudioProcessorValueTreeState parameters;
    std::unique_ptr<juce::PropertiesFile> uiSettingsFile;
    std::atomic<int> uiSkinId { 2 };
    std::atomic<int> uiScalePercent { 100 };
    std::atomic<int> effectOrderCode { 0xe4 }; // [0, 1, 2, 3]
    std::atomic<int> activeEffectMask { 0x07 };
    std::array<std::atomic<int>, 4> pedalColorIds { 2, 4, 3, 1 };

    std::atomic<float>* driveParameter = nullptr;
    std::atomic<float>* toneParameter = nullptr;
    std::atomic<float>* levelParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* enabledParameter = nullptr;

    std::atomic<float>* fuzzDriveParameter = nullptr;
    std::atomic<float>* fuzzToneParameter = nullptr;
    std::atomic<float>* fuzzLevelParameter = nullptr;
    std::atomic<float>* fuzzMixParameter = nullptr;
    std::atomic<float>* fuzzEnabledParameter = nullptr;

    std::atomic<float>* chorusRateParameter = nullptr;
    std::atomic<float>* chorusDepthParameter = nullptr;
    std::atomic<float>* chorusMixParameter = nullptr;
    std::atomic<float>* chorusFeedbackParameter = nullptr;
    std::atomic<float>* chorusToneParameter = nullptr;
    std::atomic<float>* chorusWidthParameter = nullptr;
    std::atomic<float>* chorusEnabledParameter = nullptr;

    ufx::OverdriveDSP overdrive;
    ufx::FuzzDSP fuzz;
    ufx::ChorusDSP chorus;
    ufx::HardClipDSP hardClip;

    std::atomic<float>* clipInputGainParameter = nullptr;
    std::atomic<float>* clipThresholdParameter = nullptr;
    std::atomic<float>* clipLevelParameter = nullptr;
    std::atomic<float>* clipMixParameter = nullptr;
    std::atomic<float>* clipEnabledParameter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessor)
};
