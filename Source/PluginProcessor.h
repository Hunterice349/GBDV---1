#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include "PluginStateSafety.h"
#include <memory>
#include <cstdint>

#include "FX/OverdriveDSP.h"
#include "FX/FuzzDSP.h"
#include "FX/ChorusDSP.h"
#include "FX/HardClipDSP.h"
#include "FX/PedalModDSP.h"
#include "FX/CabinetDSP.h"
#include "FX/ParametricEQDSP.h"
#include "FX/CompressorDSP.h"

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
    float consumeOutputPeakLeft() noexcept { return outputPeakLeft.exchange(0.0f, std::memory_order_relaxed); }
    float consumeOutputPeakRight() noexcept { return outputPeakRight.exchange(0.0f, std::memory_order_relaxed); }
    bool copyLatestSpectrumSamples(float* destination, int numSamples) const noexcept;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    int getUiSkinId() const noexcept { return uiSkinId.load(std::memory_order_relaxed); }
    int getUiScalePercent() const noexcept { return uiScalePercent.load(std::memory_order_relaxed); }
    bool isOledFrameVisible() const noexcept { return oledFrameVisible.load(std::memory_order_relaxed); }
    int getWorkspaceMode() const noexcept { return workspaceMode.load(std::memory_order_relaxed); }
    void setWorkspaceMode(int mode);
    void setOledFrameVisible(bool visible);
    void setUiSkinId(int skinId);
    void setUiScalePercent(int scalePercent);
    void setCustomSkinData(const juce::String& base64Data);
    juce::String getCustomSkinData() const;
    int getKnobStyle(int knobIndex) const noexcept;
    void setKnobStyle(int knobIndex, int styleIndex);

    std::array<int, 10> getEffectOrder() const noexcept;
    void setEffectOrder(const std::array<int, 10>& order);
    bool moveEffectInChain(int fromSlot, int toSlot);
    bool isEffectInChain(int effectIndex) const noexcept;
    void setEffectInChain(int effectIndex, bool active);
    int getSlotEffectIndex(int slotIndex) const noexcept;
    bool isSlotEnabled(int slotIndex) const noexcept;
    void setSlotEnabled(int slotIndex, bool enabled);
    int getPedalColorId(int effectIndex) const noexcept;
    void setPedalColorId(int effectIndex, int colorId);

private:
    static int normaliseUiScalePercent(int scalePercent) noexcept;
    static int normaliseUiSkinId(int skinId) noexcept;
    gbdv::state::PedalChainLayout capturePedalChainLayout() const noexcept;
    void applyPedalChainLayout(const gbdv::state::PedalChainLayout& layout,
                               bool notifyHost, bool persistUiSettings);
    void normalisePedalChainLayout(bool notifyHost, bool persistUiSettings);
    void migrateLegacyEffectMixToSlots(const std::array<int, 10>& order, std::uint32_t activeMask);

    juce::AudioProcessorValueTreeState parameters;
    std::unique_ptr<juce::PropertiesFile> uiSettingsFile;
    juce::String customSkinDataBase64;
    mutable juce::CriticalSection customSkinDataLock;
    std::atomic<int> workspaceMode { 1 };
    std::atomic<int> uiSkinId { 2 };
    std::atomic<int> uiScalePercent { 100 };
    std::atomic<bool> oledFrameVisible { true };
    // Lock-free audio-to-UI peak handoff; the editor consumes the maximum
    // observed block peak at its own timer rate.
    std::atomic<float> outputPeakLeft { 0.0f };
    std::atomic<float> outputPeakRight { 0.0f };
    // Atomic circular history keeps the audio thread lock-free and lets the UI
    // analyse a recent mono fold-down without touching the live audio buffer.
    static constexpr std::size_t spectrumBufferSize = 32768;
    std::array<std::atomic<float>, spectrumBufferSize> spectrumSamples {};
    std::atomic<std::uint64_t> spectrumWriteCounter { 0 };
    std::array<std::atomic<int>, 9> knobStyleIds {};
    std::atomic<std::uint64_t> effectOrderCode { 0x9876542310ULL }; // ten 4-bit effect indices
    std::atomic<std::uint32_t> activeEffectMask { 0x07 };
    // Bypass is stored per chain position, not per effect identity. Reordering
    // effects therefore leaves each physical footswitch attached to its slot.
    std::atomic<std::uint16_t> slotEnabledMask { 0x03ffu };
    std::array<std::atomic<float>*, 10> slotMixParameters {};
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, 10> slotMixSmoothers;
    juce::AudioBuffer<float> slotDryBuffer;
    std::array<std::atomic<int>, 13> pedalColorIds { 2, 4, 3, 1, 5, 6, 7, 8, 2, 3, 6, 5, 4 };

    std::atomic<float>* driveParameter = nullptr;
    std::atomic<float>* toneParameter = nullptr;
    std::atomic<float>* levelParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* enabledParameter = nullptr;
    std::atomic<float>* driveMixParameter = nullptr;
    std::atomic<float>* driveBassParameter = nullptr;
    std::atomic<float>* driveMidParameter = nullptr;
    std::atomic<float>* driveTrebleParameter = nullptr;
    std::atomic<float>* driveBoostParameter = nullptr;
    std::atomic<float>* driveMidFrequencyParameter = nullptr;
    std::atomic<float>* driveGateParameter = nullptr;
    std::atomic<float>* driveBodyParameter = nullptr;
    std::atomic<float>* drivePresenceParameter = nullptr;
    std::atomic<float>* driveBoostEnabledParameter = nullptr;
    std::atomic<float>* driveBoostPreParameter = nullptr;
    std::atomic<float>* masterEnabledParameter = nullptr;

    std::atomic<float>* fuzzDriveParameter = nullptr;
    std::atomic<float>* fuzzToneParameter = nullptr;
    std::atomic<float>* fuzzLevelParameter = nullptr;
    std::atomic<float>* fuzzMixParameter = nullptr;
    std::atomic<float>* fuzzEnabledParameter = nullptr;
    std::atomic<float>* fuzzVoiceParameter = nullptr;
    std::atomic<float>* fuzzCircuitParameter = nullptr;

    std::atomic<float>* chorusRateParameter = nullptr;
    std::atomic<float>* chorusDepthParameter = nullptr;
    std::atomic<float>* chorusMixParameter = nullptr;
    std::atomic<float>* chorusFeedbackParameter = nullptr;
    std::atomic<float>* chorusToneParameter = nullptr;
    std::atomic<float>* chorusWidthParameter = nullptr;
    std::atomic<float>* chorusEnabledParameter = nullptr;
    std::atomic<float>* chorusModeParameter = nullptr;

    ufx::OverdriveDSP overdrive;
    // Independent DSP memory/state for each physical fuzz slot.
    std::array<ufx::FuzzDSP, 10> fuzzSlotDSPs {};
    ufx::ChorusDSP chorus;
    ufx::HardClipDSP hardClip;

    std::atomic<float>* clipInputGainParameter = nullptr;
    std::atomic<float>* clipThresholdParameter = nullptr;
    std::atomic<float>* clipLevelParameter = nullptr;
    std::atomic<float>* clipMixParameter = nullptr;
    std::atomic<float>* clipEnabledParameter = nullptr;

    std::array<std::array<std::atomic<float>*, 7>, 6> pedalModParameters {};
    std::array<std::atomic<float>*, 15> cabinetParameters {};
    std::array<std::atomic<float>*, 8> eqParameters {};
    std::array<std::atomic<float>*, 8> compressorParameters {};
    ufx::CabinetDSP cabinet;
    ufx::ParametricEQDSP parametricEQ;
    ufx::CompressorDSP compressor;
    std::array<ufx::PedalModDSP, 6> pedalModEffects {
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::phaser),
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::ringModulator),
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::flanger),
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::tremolo),
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::vibrato),
        ufx::PedalModDSP(ufx::PedalModDSP::Mode::delay)
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UniversalFXEngineAudioProcessor)
};
