#include "PluginProcessor.h"
#include "SkinImageSafety.h"
#include "PluginEditor.h"
#include "PluginStateSafety.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr auto defaultPedalOrderCode = gbdv::state::defaultPedalOrderCode;
} // namespace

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

    uiSkinId.store(normaliseUiSkinId(uiSettingsFile->getIntValue("uiSkinId", 2)),
                   std::memory_order_relaxed);
    uiScalePercent.store(normaliseUiScalePercent(uiSettingsFile->getIntValue("uiScalePercent", 100)),
                         std::memory_order_relaxed);
    oledFrameVisible.store(uiSettingsFile->getBoolValue("oledFrameVisible", true),
                           std::memory_order_relaxed);
    const auto storedOrderText = uiSettingsFile->getValue("effectOrderCode", "654820254480");
    const auto storedOrder = static_cast<std::uint64_t>(std::max<juce::int64>(static_cast<juce::int64>(0), storedOrderText.getLargeIntValue()));
    effectOrderCode.store(storedOrder <= 0xffULL || !gbdv::state::isValidPedalOrderCode(storedOrder) ? defaultPedalOrderCode : storedOrder,
                          std::memory_order_relaxed);
    activeEffectMask.store(static_cast<std::uint32_t>(uiSettingsFile->getIntValue("activeEffectMask", 0x03)) & 0x3fffu;
                           std::memory_order_relaxed);
    slotEnabledMask.store(static_cast<std::uint16_t>(uiSettingsFile->getIntValue("slotEnabledMask", 0x03ff)) & 0x03ffu,
                          std::memory_order_relaxed);
    for (int i = 0; i < 14; ++i)
        pedalColorIds[static_cast<std::size_t>(i)].store(
            juce::jlimit(1, 8, uiSettingsFile->getIntValue("pedalColor" + juce::String(i), i + 1)),
            std::memory_order_relaxed);
    parameters.state.setProperty("uiSkinId", getUiSkinId(), nullptr);
    parameters.state.setProperty("uiScalePercent", getUiScalePercent(), nullptr);
    parameters.state.setProperty("oledFrameVisible", isOledFrameVisible(), nullptr);
    parameters.state.setProperty("workspaceMode", getWorkspaceMode(), nullptr);
    parameters.state.setProperty("effectOrderCode", static_cast<juce::int64>(effectOrderCode.load()), nullptr);
    parameters.state.setProperty("activeEffectMask", static_cast<int>(activeEffectMask.load()), nullptr);
    parameters.state.setProperty("slotEnabledMask", static_cast<int>(slotEnabledMask.load()), nullptr);
    for (int i = 0; i < 14; ++i)
        parameters.state.setProperty("pedalColor" + juce::String(i),
            pedalColorIds[static_cast<std::size_t>(i)].load(), nullptr);

    driveParameter = parameters.getRawParameterValue("drive");
    toneParameter = parameters.getRawParameterValue("tone");
    levelParameter = parameters.getRawParameterValue("level");
    mixParameter = parameters.getRawParameterValue("mix");
    enabledParameter = parameters.getRawParameterValue("enabled");
    driveMixParameter = parameters.getRawParameterValue("driveMix");
    driveBassParameter = parameters.getRawParameterValue("driveBass");
    driveMidParameter = parameters.getRawParameterValue("driveMid");
    driveTrebleParameter = parameters.getRawParameterValue("driveTreble");
    driveBoostParameter = parameters.getRawParameterValue("driveBoost");
    driveMidFrequencyParameter = parameters.getRawParameterValue("driveMidFrequency");
    driveGateParameter = parameters.getRawParameterValue("driveGate");
    driveBoostEnabledParameter = parameters.getRawParameterValue("driveBoostEnabled");
    driveBoostPreParameter = parameters.getRawParameterValue("driveBoostPre");

    fuzzDriveParameter = parameters.getRawParameterValue("fuzzDrive");
    fuzzToneParameter = parameters.getRawParameterValue("fuzzTone");
    fuzzLevelParameter = parameters.getRawParameterValue("fuzzLevel");
    fuzzMixParameter = parameters.getRawParameterValue("fuzzMix");
    fuzzEnabledParameter = parameters.getRawParameterValue("fuzzEnabled");
    fuzzSiliconParameter = parameters.getRawParameterValue("fuzzTransistor");

    chorusRateParameter = parameters.getRawParameterValue("chorusRate");
    chorusDepthParameter = parameters.getRawParameterValue("chorusDepth");
    chorusMixParameter = parameters.getRawParameterValue("chorusMix");
    chorusFeedbackParameter = parameters.getRawParameterValue("chorusFeedback");
    chorusToneParameter = parameters.getRawParameterValue("chorusTone");
    chorusWidthParameter = parameters.getRawParameterValue("chorusWidth");
    chorusEnabledParameter = parameters.getRawParameterValue("chorusEnabled");

    clipInputGainParameter = parameters.getRawParameterValue("clipInputGain");
    clipThresholdParameter = parameters.getRawParameterValue("clipThreshold");
    clipLevelParameter = parameters.getRawParameterValue("clipLevel");
    clipMixParameter = parameters.getRawParameterValue("clipMix");
    clipEnabledParameter = parameters.getRawParameterValue("clipEnabled");

    static constexpr std::array<const char*, 6> modPrefixes {
        "phaser", "ring", "flanger", "tremolo", "vibrato", "delay"
    };
    static constexpr std::array<const char*, 7> suffixes {
        "Rate", "Depth", "Mix", "Feedback", "Tone", "Width", "Enabled"
    };
    for (std::size_t effect = 0; effect < modPrefixes.size(); ++effect)
        for (std::size_t parameter = 0; parameter < suffixes.size(); ++parameter)
            pedalModParameters[effect][parameter] = parameters.getRawParameterValue(
                juce::String(modPrefixes[effect]) + suffixes[parameter]);
    static constexpr std::array<const char*, 15> cabinetIds {
        "cabDrive", "cabLowCut", "cabHighCut", "cabPresence", "cabMicBlend",
        "cabMicPosition", "cabLevel", "cabMix", "cabEnabled",
        "cabMicAGain", "cabMicBGain", "cabMicAPosition", "cabMicBPosition",
        "cabMicAEnabled", "cabMicBEnabled"
    };
    for (std::size_t i = 0; i < cabinetIds.size(); ++i)
        cabinetParameters[i] = parameters.getRawParameterValue(cabinetIds[i]);
    static constexpr std::array<const char*, 8> eqIds {
        "eqLow", "eqMidGain", "eqMidFrequency", "eqMidQ",
        "eqHigh", "eqOutput", "eqMix", "eqEnabled"
    };
    for (std::size_t i = 0; i < eqIds.size(); ++i)
        eqParameters[i] = parameters.getRawParameterValue(eqIds[i]);
    static constexpr std::array<const char*, 8> compressorIds {
        "compThreshold", "compRatio", "compAttack", "compRelease",
        "compKnee", "compMakeup", "compMix", "compressorEnabled"
    };
    for (std::size_t i = 0; i < compressorIds.size(); ++i)
        compressorParameters[i] = parameters.getRawParameterValue(compressorIds[i]);
    static constexpr std::array<const char*, 5> aiToneIds { "aitoneSpeed", "aitoneDepth", "aitoneControl", "aitoneMode", "aitoneRouting" };
    for (std::size_t i = 0; i < aiToneIds.size(); ++i)
        aiToneParameters[i] = parameters.getRawParameterValue(aiToneIds[i]);

    masterEnabledParameter = parameters.getRawParameterValue("masterEnabled");
    for (std::size_t i = 0; i < slotMixParameters.size(); ++i)
        slotMixParameters[i] = parameters.getRawParameterValue("slotMix" + juce::String(static_cast<int>(i + 1)));

    // Convert former per-effect MIX defaults into the single slot MIX,
    // then compact any legacy/global chain layout before exposing controls.
    migrateLegacyEffectMixToSlots(getEffectOrder(), activeEffectMask.load(std::memory_order_relaxed));
    normalisePedalChainLayout(false, true);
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

int UniversalFXEngineAudioProcessor::normaliseUiSkinId(int skinId) noexcept
{
    // Legacy factory artwork IDs 29..68 now point at the first 40 entries
    // in the replacement library, preserving older FL Studio project states.
    if (skinId >= 29 && skinId <= 68)
        return 69 + (skinId - 29);
    return juce::jlimit(1, 182, skinId);
}

void UniversalFXEngineAudioProcessor::setUiSkinId(int skinId)
{
    const auto safeSkin = normaliseUiSkinId(skinId);
    uiSkinId.store(safeSkin, std::memory_order_relaxed);
    parameters.state.setProperty("uiSkinId", safeSkin, nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("uiSkinId", safeSkin);
        uiSettingsFile->saveIfNeeded();
    }
}

void UniversalFXEngineAudioProcessor::setCustomSkinData(const juce::String& base64Data)
{
    constexpr std::size_t maxEmbeddedSkinBytes = 5u * 1024u * 1024u;
    if (base64Data.length() > 7 * 1024 * 1024) return;
    juce::MemoryBlock decoded;
    if (base64Data.isNotEmpty()
        && (!decoded.fromBase64Encoding(base64Data) || decoded.getSize() > maxEmbeddedSkinBytes
            || !SkinImageSafety::isSafeData(decoded.getData(), decoded.getSize()))) return;
    {
        const juce::ScopedLock lock(customSkinDataLock);
        customSkinDataBase64 = base64Data;
    }
    parameters.state.setProperty("customSkinData", base64Data, nullptr);
}

juce::String UniversalFXEngineAudioProcessor::getCustomSkinData() const
{
    const juce::ScopedLock lock(customSkinDataLock);
    return customSkinDataBase64;
}

void UniversalFXEngineAudioProcessor::setWorkspaceMode(int mode)
{
    const int safeMode = juce::jlimit(1, 2, mode);
    workspaceMode.store(safeMode, std::memory_order_relaxed);
    parameters.state.setProperty("workspaceMode", safeMode, nullptr);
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

void UniversalFXEngineAudioProcessor::setOledFrameVisible(bool visible)
{
    oledFrameVisible.store(visible, std::memory_order_relaxed);
    parameters.state.setProperty("oledFrameVisible", visible, nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("oledFrameVisible", visible);
        uiSettingsFile->saveIfNeeded();
    }
}

int UniversalFXEngineAudioProcessor::getKnobStyle(int knobIndex) const noexcept
{
    if (knobIndex < 0 || knobIndex >= static_cast<int>(knobStyleIds.size()))
        return 0;
    return juce::jlimit(0, 13,
        knobStyleIds[static_cast<std::size_t>(knobIndex)].load(std::memory_order_relaxed));
}

void UniversalFXEngineAudioProcessor::setKnobStyle(int knobIndex, int styleIndex)
{
    if (knobIndex < 0 || knobIndex >= static_cast<int>(knobStyleIds.size()))
        return;
    const int safeStyle = juce::jlimit(0, 13, styleIndex);
    knobStyleIds[static_cast<std::size_t>(knobIndex)].store(safeStyle, std::memory_order_relaxed);
    parameters.state.setProperty("knobStyle" + juce::String(knobIndex), safeStyle, nullptr);
}

std::array<int, 10> UniversalFXEngineAudioProcessor::getEffectOrder() const noexcept
{
    return gbdv::state::decodePedalOrder(effectOrderCode.load(std::memory_order_relaxed));
}

void UniversalFXEngineAudioProcessor::setEffectOrder(const std::array<int, 10>& order)
{
    std::uint64_t code = 0;
    if (!gbdv::state::encodePedalOrder(order, code)
        || !gbdv::state::isValidPedalOrderCode(code))
        return;

    effectOrderCode.store(code, std::memory_order_relaxed);
    parameters.state.setProperty("effectOrderCode", static_cast<juce::int64>(code), nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("effectOrderCode", juce::String(static_cast<juce::int64>(code)));
        uiSettingsFile->saveIfNeeded();
    }
}

bool UniversalFXEngineAudioProcessor::isEffectInChain(int effectIndex) const noexcept
{
    if (effectIndex < 0 || effectIndex >= 14) return false;
    return (activeEffectMask.load(std::memory_order_relaxed) & (1u << effectIndex)) != 0;
}

int UniversalFXEngineAudioProcessor::getSlotEffectIndex(int slotIndex) const noexcept
{
    if (slotIndex < 0 || slotIndex >= 10) return -1;
    return getEffectOrder()[static_cast<std::size_t>(slotIndex)];
}

bool UniversalFXEngineAudioProcessor::isSlotEnabled(int slotIndex) const noexcept
{
    if (slotIndex < 0 || slotIndex >= 10) return false;
    return (slotEnabledMask.load(std::memory_order_relaxed)
        & static_cast<std::uint16_t>(1u << slotIndex)) != 0;
}

void UniversalFXEngineAudioProcessor::setSlotEnabled(int slotIndex, bool enabled)
{
    if (slotIndex < 0 || slotIndex >= 10) return;
    auto mask = slotEnabledMask.load(std::memory_order_relaxed);
    const auto bit = static_cast<std::uint16_t>(1u << slotIndex);
    mask = enabled ? static_cast<std::uint16_t>(mask | bit)
                   : static_cast<std::uint16_t>(mask & static_cast<std::uint16_t>(~bit));
    slotEnabledMask.store(mask, std::memory_order_relaxed);
    parameters.state.setProperty("slotEnabledMask", static_cast<int>(mask), nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("slotEnabledMask", static_cast<int>(mask));
        uiSettingsFile->saveIfNeeded();
    }
}

void UniversalFXEngineAudioProcessor::migrateLegacyEffectMixToSlots(
    const std::array<int, 10>& order, std::uint32_t activeMask)
{
    static constexpr std::array<const char*, 13> legacyInternalMixIds {
        "mix", "fuzzMix", "chorusMix", "clipMix", "phaserMix", "ringMix",
        "flangerMix", "tremoloMix", "vibratoMix", "delayMix", "cabMix", "eqMix", "compMix"
    };

    for (std::size_t slot = 0; slot < order.size(); ++slot)
    {
        const int effect = order[slot];
        if (effect < 0 || effect >= static_cast<int>(legacyInternalMixIds.size())
            || (activeMask & (1u << effect)) == 0u)
            continue;

        const float slotMix = slotMixParameters[slot] != nullptr
            ? slotMixParameters[slot]->load(std::memory_order_relaxed) : 100.0f;
        const auto* internalMix = parameters.getRawParameterValue(
            legacyInternalMixIds[static_cast<std::size_t>(effect)]);
        const float effectMix = internalMix != nullptr
            ? internalMix->load(std::memory_order_relaxed) : 100.0f;
        const float combinedMix = gbdv::state::combineWetMixPercent(slotMix, effectMix);
        const auto slotMixId = "slotMix" + juce::String(static_cast<int>(slot + 1));
        if (auto* slotParameter = parameters.getParameter(slotMixId))
            slotParameter->setValue(slotParameter->convertTo0to1(combinedMix));
    }

    // DSP now receives a fully-wet signal; the per-slot MIX is the only
    // audible dry/wet stage. The old APVTS IDs remain for project compatibility.
    for (const auto* id : legacyInternalMixIds)
        if (auto* parameter = parameters.getParameter(id))
            parameter->setValue(1.0f);
}

gbdv::state::PedalChainLayout UniversalFXEngineAudioProcessor::capturePedalChainLayout() const noexcept
{
    std::array<float, 10> mixes {};
    for (std::size_t slot = 0; slot < mixes.size(); ++slot)
        mixes[slot] = slotMixParameters[slot] != nullptr
            ? slotMixParameters[slot]->load(std::memory_order_relaxed) : 100.0f;

    return gbdv::state::compactPedalChain(
        getEffectOrder(), activeEffectMask.load(std::memory_order_relaxed),
        mixes, slotEnabledMask.load(std::memory_order_relaxed));
}

void UniversalFXEngineAudioProcessor::applyPedalChainLayout(
    const gbdv::state::PedalChainLayout& layout, bool notifyHost, bool persistUiSettings)
{
    std::uint64_t encodedOrder = 0;
    // The active processor still owns one DSP instance per effect type.
    // Reject duplicate type layouts until per-slot DSP and parameter state exist.
    if (!gbdv::state::encodePedalOrder(layout.order, encodedOrder)
        || !gbdv::state::isValidPedalOrderCode(encodedOrder))
        return;

    // Slot MIX parameters are host-automatable. Transfer values through the
    // APVTS parameter API so each MIX and bypass state follows its pedal.
    for (std::size_t slot = 0; slot < layout.mixValues.size(); ++slot)
    {
        const auto id = "slotMix" + juce::String(static_cast<int>(slot + 1));
        auto* parameter = parameters.getParameter(id);
        const float current = slotMixParameters[slot] != nullptr
            ? slotMixParameters[slot]->load(std::memory_order_relaxed) : 100.0f;
        const float target = juce::jlimit(0.0f, 100.0f,
            std::isfinite(layout.mixValues[slot]) ? layout.mixValues[slot] : 100.0f);
        if (parameter != nullptr && std::abs(current - target) > 0.001f)
        {
            const float normalised = parameter->convertTo0to1(target);
            if (notifyHost) parameter->setValueNotifyingHost(normalised);
            else parameter->setValue(normalised);
        }
    }

    effectOrderCode.store(encodedOrder, std::memory_order_relaxed);
    activeEffectMask.store(layout.activeMask, std::memory_order_relaxed);
    slotEnabledMask.store(layout.enabledMask, std::memory_order_relaxed);
    parameters.state.setProperty("effectOrderCode", static_cast<juce::int64>(encodedOrder), nullptr);
    parameters.state.setProperty("activeEffectMask", static_cast<int>(layout.activeMask), nullptr);
    parameters.state.setProperty("slotEnabledMask", static_cast<int>(layout.enabledMask), nullptr);

    if (persistUiSettings && uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("effectOrderCode", juce::String(static_cast<juce::int64>(encodedOrder)));
        uiSettingsFile->setValue("activeEffectMask", static_cast<int>(layout.activeMask));
        uiSettingsFile->setValue("slotEnabledMask", static_cast<int>(layout.enabledMask));
        uiSettingsFile->saveIfNeeded();
    }
}

void UniversalFXEngineAudioProcessor::normalisePedalChainLayout(
    bool notifyHost, bool persistUiSettings)
{
    applyPedalChainLayout(capturePedalChainLayout(), notifyHost, persistUiSettings);
}

bool UniversalFXEngineAudioProcessor::moveEffectInChain(int fromSlot, int toSlot)
{
    auto layout = capturePedalChainLayout();
    if (fromSlot < 0 || toSlot < 0
        || !gbdv::state::swapPedalSlots(layout,
            static_cast<std::size_t>(fromSlot), static_cast<std::size_t>(toSlot)))
        return false;

    applyPedalChainLayout(layout, true, true);
    return true;
}

void UniversalFXEngineAudioProcessor::setEffectInChain(int effectIndex, bool active)
{
    if (effectIndex < 0 || effectIndex >= 14) return;

    // Duplicate insertion is intentionally blocked at the processor boundary.
    // The UI is not a safety boundary: external callers and restored states
    // must not route two slots through the same mutable DSP object.
    if (active && isEffectInChain(effectIndex)) return;
    if (!active && !isEffectInChain(effectIndex)) return;

    auto layout = capturePedalChainLayout();
    const bool changed = active
        ? gbdv::state::appendPedal(layout, effectIndex)
        : gbdv::state::removePedal(layout, effectIndex);
    if (!changed) return;

    applyPedalChainLayout(layout, true, true);

    static constexpr std::array<const char*, 14> enableIds {
        "enabled", "fuzzEnabled", "chorusEnabled", "clipEnabled",
        "phaserEnabled", "ringEnabled", "flangerEnabled", "tremoloEnabled",
        "vibratoEnabled", "delayEnabled", "cabEnabled", "eqEnabled", "compressorEnabled", "aitoneEnabled"
    };
    if (auto* parameter = parameters.getParameter(enableIds[static_cast<std::size_t>(effectIndex)]))
        parameter->setValueNotifyingHost(active ? 1.0f : 0.0f);
}
int UniversalFXEngineAudioProcessor::getPedalColorId(int effectIndex) const noexcept
{
    if (effectIndex < 0 || effectIndex >= 14) return 1;
    return pedalColorIds[static_cast<std::size_t>(effectIndex)].load(std::memory_order_relaxed);
}

void UniversalFXEngineAudioProcessor::setPedalColorId(int effectIndex, int colorId)
{
    if (effectIndex < 0 || effectIndex >= 14) return;
    const auto safeColor = juce::jlimit(1, 8, colorId);
    pedalColorIds[static_cast<std::size_t>(effectIndex)].store(safeColor, std::memory_order_relaxed);
    parameters.state.setProperty("pedalColor" + juce::String(effectIndex), safeColor, nullptr);
    if (uiSettingsFile != nullptr)
    {
        uiSettingsFile->setValue("pedalColor" + juce::String(effectIndex), safeColor);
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
        juce::ParameterID { "driveMix", 1 }, "Drive Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveBass", 1 }, "Drive Bass",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveMid", 1 }, "Drive Midrange",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveTreble", 1 }, "Drive Treble",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveBoost", 1 }, "Drive Boost",
        juce::NormalisableRange<float>(0.0f, 18.0f, 0.1f), 6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveMidFrequency", 1 }, "Drive Mid Frequency",
        juce::NormalisableRange<float>(200.0f, 2500.0f, 1.0f, 0.35f), 900.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "driveGate", 1 }, "Drive Gate",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "driveBoostEnabled", 1 }, "Drive Boost Enabled", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "driveBoostPre", 1 }, "Drive Boost Before Clipping", false));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzDrive", 1 }, "Fuzz",
        juce::NormalisableRange<float>(0.0f, 48.0f, 0.01f), 24.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzTone", 1 }, "Fuzz Tone (legacy)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzLevel", 1 }, "Volume",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "fuzzMix", 1 },
        "Fuzz Mix", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "fuzzEnabled", 1 }, "Fuzz Enabled", true));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "fuzzTransistor", 1 }, "Fuzz Transistor",
        juce::StringArray { "Germanium", "Silicon" }, 0));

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
        juce::ParameterID { "chorusEnabled", 1 }, "Chorus Enabled", true));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "clipInputGain", 1 }, "Hard Clip Input",
        juce::NormalisableRange<float>(0.0f, 36.0f, 0.01f), 6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "clipThreshold", 1 }, "Hard Clip Threshold",
        juce::NormalisableRange<float>(0.05f, 1.0f, 0.001f), 0.72f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "clipLevel", 1 }, "Hard Clip Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.01f), -2.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "clipMix", 1 }, "Hard Clip Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "clipEnabled", 1 }, "Hard Clip Enabled", false));

    const auto addModPedal = [&layout](const juce::String& prefix,
                                       const juce::String& displayName,
                                       float defaultRate)
    {
        const bool ringCarrier = prefix == "ring";
        const bool delayTime = prefix == "delay";
        const auto rateRange = ringCarrier
            ? juce::NormalisableRange<float>(30.0f, 2000.0f, 1.0f)
            : (delayTime ? juce::NormalisableRange<float>(80.0f, 1500.0f, 1.0f)
                         : juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f));
        const auto rateUnit = delayTime ? "ms" : "Hz";
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Rate", 1 }, displayName + " Rate",
            rateRange, defaultRate,
            juce::AudioParameterFloatAttributes().withLabel(rateUnit)));
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Depth", 1 }, displayName + " Depth",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Mix", 1 }, displayName + " Mix",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Feedback", 1 }, displayName + " Feedback",
            juce::NormalisableRange<float>(0.0f, 75.0f, 0.1f), 15.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Tone", 1 }, displayName + " Tone",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 70.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::make_unique<FloatParameter>(
            juce::ParameterID { prefix + "Width", 1 }, displayName + " Stereo Width",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 90.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefix + "Enabled", 1 }, displayName + " Enabled", false));
    };
    addModPedal("phaser", "Phaser", 0.7f);
    addModPedal("ring", "Ring Modulator", 440.0f);
    addModPedal("flanger", "Flanger", 0.35f);
    addModPedal("tremolo", "Tremolo", 4.0f);
    addModPedal("vibrato", "Vibrato", 5.0f);
    addModPedal("delay", "Delay Time", 420.0f);

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabDrive", 1 }, "Cabinet Amp Drive",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.01f), 8.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabLowCut", 1 }, "Cabinet Low Cut",
        juce::NormalisableRange<float>(20.0f, 250.0f, 0.1f), 75.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabHighCut", 1 }, "Cabinet High Cut",
        juce::NormalisableRange<float>(1500.0f, 18000.0f, 1.0f), 7500.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabPresence", 1 }, "Cabinet Presence",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicBlend", 1 }, "Cabinet Mic Blend",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicPosition", 1 }, "Cabinet Mic Position",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabLevel", 1 }, "Cabinet Output",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.01f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMix", 1 }, "Cabinet Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "cabEnabled", 1 }, "Amp & Cabinet Enabled", false));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicAGain", 1 }, "Mic A Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicBGain", 1 }, "Mic B Level",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicAPosition", 1 }, "Mic A Pan",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "cabMicBPosition", 1 }, "Mic B Pan",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "cabMicAEnabled", 1 }, "Microphone A Enabled", true));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "cabMicBEnabled", 1 }, "Microphone B Enabled", true));

    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqLow", 1 }, "EQ Low Shelf",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqMidGain", 1 }, "EQ Mid Gain",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqMidFrequency", 1 }, "EQ Mid Frequency",
        juce::NormalisableRange<float>(40.0f, 16000.0f, 1.0f, 0.35f), 1000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqMidQ", 1 }, "EQ Mid Q",
        juce::NormalisableRange<float>(0.25f, 4.0f, 0.01f), 0.9f));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqHigh", 1 }, "EQ High Shelf",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqOutput", 1 }, "EQ Output",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(
        juce::ParameterID { "eqMix", 1 }, "EQ Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "eqEnabled", 1 }, "Parametric EQ Enabled", false));

    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compThreshold", 1 }, "Compressor Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -18.0f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compRatio", 1 }, "Compressor Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f), 3.0f, juce::AudioParameterFloatAttributes().withLabel(":1")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compAttack", 1 }, "Compressor Attack",
        juce::NormalisableRange<float>(0.1f, 200.0f, 0.1f, 0.5f), 10.0f, juce::AudioParameterFloatAttributes().withLabel("ms")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compRelease", 1 }, "Compressor Release",
        juce::NormalisableRange<float>(5.0f, 1000.0f, 1.0f, 0.5f), 100.0f, juce::AudioParameterFloatAttributes().withLabel("ms")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compKnee", 1 }, "Compressor Knee",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.1f), 6.0f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compMakeup", 1 }, "Compressor Makeup Gain",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "compMix", 1 }, "Compressor Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "compressorEnabled", 1 }, "Compressor Enabled", false));

    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "aitoneSpeed", 1 }, "AiTone Speed", juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f), 0.8f, juce::AudioParameterFloatAttributes().withLabel("Hz")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "aitoneDepth", 1 }, "AiTone Depth", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<FloatParameter>(juce::ParameterID { "aitoneControl", 1 }, "AiTone Control", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "aitoneMode", 1 }, "AiTone Mode", juce::StringArray { "Vibra", "Phaser", "Tremolo", "Flanger", "Chorus", "Rotary", "Liquid", "Auto Wah", "Stutter", "Ring", "Low Bit" }, 4));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "aitoneRouting", 1 }, "AiTone Routing", juce::StringArray { "Serial", "Parallel" }, 0));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "aitoneEnabled", 1 }, "AiTone Enabled", true));

    // Independent wet/dry control for each physical chain position.
    for (int i = 0; i < 10; ++i)
    {
        const auto id = "slotMix" + juce::String(i + 1);
        layout.add(std::make_unique<FloatParameter>(juce::ParameterID { id, 1 },
            "Slot " + juce::String(i + 1) + " Mix",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));
    }

    // Global hardware footswitch: false means transparent host bypass, not silence.
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "masterEnabled", 1 }, "Master Power", true));

    return layout;
}

void UniversalFXEngineAudioProcessor::prepareToPlay(
    double sampleRate,
    int maximumExpectedSamplesPerBlock)
{
    outputPeakLeft.store(0.0f, std::memory_order_relaxed);
    slotDryBuffer.setSize(juce::jmax(1, juce::jmin(2, getTotalNumOutputChannels())),
                          juce::jmax(1, maximumExpectedSamplesPerBlock), false, false, true);
    for (auto& smoother : slotMixSmoothers)
    {
        smoother.reset(sampleRate, 0.02);
        smoother.setCurrentAndTargetValue(1.0f);
    }
    outputPeakRight.store(0.0f, std::memory_order_relaxed);
    spectrumWriteCounter.store(0, std::memory_order_relaxed);
    for (auto& sample : spectrumSamples)
        sample.store(0.0f, std::memory_order_relaxed);
    overdrive.prepare(sampleRate, getTotalNumOutputChannels());
    for (auto& fuzzSlot : fuzzSlotDSPs)
        fuzzSlot.prepare(sampleRate, getTotalNumOutputChannels());
    chorus.prepare(sampleRate, getTotalNumOutputChannels());
    hardClip.prepare(sampleRate, getTotalNumOutputChannels());
    parametricEQ.prepare(sampleRate, getTotalNumOutputChannels());
    compressor.prepare(sampleRate, getTotalNumOutputChannels());

    const ufx::OverdriveDSP::Parameters od {
        driveParameter != nullptr ? driveParameter->load(std::memory_order_relaxed) : 12.0f,
        toneParameter != nullptr ? toneParameter->load(std::memory_order_relaxed) : 0.65f,
        levelParameter != nullptr ? levelParameter->load(std::memory_order_relaxed) : 0.0f,
        1.0f,
        enabledParameter == nullptr || enabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        driveBassParameter != nullptr ? driveBassParameter->load(std::memory_order_relaxed) : 0.0f,
        driveMidParameter != nullptr ? driveMidParameter->load(std::memory_order_relaxed) : 0.0f,
        driveTrebleParameter != nullptr ? driveTrebleParameter->load(std::memory_order_relaxed) : 0.0f,
        driveBoostParameter != nullptr ? driveBoostParameter->load(std::memory_order_relaxed) : 6.0f,
        driveMidFrequencyParameter != nullptr ? driveMidFrequencyParameter->load(std::memory_order_relaxed) : 900.0f,
        driveGateParameter != nullptr ? driveGateParameter->load(std::memory_order_relaxed) : 0.0f,
        driveBoostEnabledParameter != nullptr && driveBoostEnabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        driveBoostPreParameter != nullptr && driveBoostPreParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    overdrive.setParameters(od);

    const ufx::FuzzDSP::Parameters fuzzParams {
        fuzzDriveParameter != nullptr ? fuzzDriveParameter->load(std::memory_order_relaxed) : 24.0f,
        fuzzToneParameter != nullptr ? fuzzToneParameter->load(std::memory_order_relaxed) : 0.55f,
        fuzzLevelParameter != nullptr ? fuzzLevelParameter->load(std::memory_order_relaxed) : 0.0f,
        1.0f,
        fuzzEnabledParameter != nullptr && fuzzEnabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        fuzzSiliconParameter != nullptr && fuzzSiliconParameter->load(std::memory_order_relaxed) >= 0.5f
            ? ufx::FuzzDSP::TransistorModel::silicon
            : ufx::FuzzDSP::TransistorModel::germanium
    };
    for (auto& fuzzSlot : fuzzSlotDSPs)
        fuzzSlot.setParameters(fuzzParams);

    const ufx::ChorusDSP::Parameters chorusParams {
        chorusRateParameter != nullptr ? chorusRateParameter->load(std::memory_order_relaxed) : 0.8f,
        chorusDepthParameter != nullptr ? chorusDepthParameter->load(std::memory_order_relaxed) * 0.01f : 0.5f,
        1.0f,
        chorusFeedbackParameter != nullptr ? chorusFeedbackParameter->load(std::memory_order_relaxed) * 0.01f : 0.12f,
        chorusToneParameter != nullptr ? chorusToneParameter->load(std::memory_order_relaxed) * 0.01f : 0.7f,
        chorusWidthParameter != nullptr ? chorusWidthParameter->load(std::memory_order_relaxed) * 0.01f : 0.9f,
        chorusEnabledParameter != nullptr && chorusEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    chorus.setParameters(chorusParams);

    const ufx::HardClipDSP::Parameters clipParams {
        clipInputGainParameter != nullptr ? clipInputGainParameter->load(std::memory_order_relaxed) : 6.0f,
        clipThresholdParameter != nullptr ? clipThresholdParameter->load(std::memory_order_relaxed) : 0.72f,
        clipLevelParameter != nullptr ? clipLevelParameter->load(std::memory_order_relaxed) : -2.0f,
        1.0f,
        clipEnabledParameter != nullptr && clipEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    hardClip.setParameters(clipParams);

    cabinet.prepare(sampleRate, getTotalNumOutputChannels());
    const auto cabValue = [this](std::size_t i, float fallback)
    {
        return cabinetParameters[i] != nullptr
            ? cabinetParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    cabinet.setParameters({
        cabValue(0, 8.0f), cabValue(1, 75.0f), cabValue(2, 7500.0f),
        cabValue(3, 45.0f) * 0.01f, cabValue(4, 35.0f) * 0.01f,
        cabValue(5, 50.0f) * 0.01f, cabValue(6, 0.0f),
        1.0f, cabValue(8, 0.0f) >= 0.5f,
        cabValue(9, 0.0f), cabValue(10, 0.0f),
        cabValue(11, 35.0f) * 0.01f, cabValue(12, 65.0f) * 0.01f,
        cabValue(13, 1.0f) >= 0.5f, cabValue(14, 1.0f) >= 0.5f
    });
    const auto eqValue = [this](std::size_t i, float fallback)
    {
        return eqParameters[i] != nullptr
            ? eqParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    parametricEQ.setParameters({
        eqValue(0, 0.0f), eqValue(1, 0.0f), eqValue(2, 1000.0f),
        eqValue(3, 0.9f), eqValue(4, 0.0f), eqValue(5, 0.0f),
        1.0f, eqValue(7, 0.0f) >= 0.5f
    });
    const auto compValue = [this](std::size_t i, float fallback)
    {
        return compressorParameters[i] != nullptr
            ? compressorParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    compressor.setParameters({
        compValue(0, -18.0f), compValue(1, 3.0f), compValue(2, 10.0f),
        compValue(3, 100.0f), compValue(4, 6.0f), compValue(5, 0.0f),
        1.0f, compValue(7, 0.0f) >= 0.5f
    });

    aiTone.prepare(sampleRate, getTotalNumOutputChannels());
    const auto aiValue = [this](std::size_t i, float fallback) { return aiToneParameters[i] != nullptr ? aiToneParameters[i]->load(std::memory_order_relaxed) : fallback; };
    aiTone.setParameters({ aiValue(0, 0.8f), aiValue(1, 50.0f) * 0.01f, aiValue(2, 50.0f) * 0.01f,
        static_cast<ufx::AiToneAT03DSP::Mode>(juce::jlimit(0, 10, juce::roundToInt(aiValue(3, 4.0f)))),
        static_cast<ufx::AiToneAT03DSP::Routing>(juce::jlimit(0, 1, juce::roundToInt(aiValue(4, 0.0f)))),
        parameters.getRawParameterValue("aitoneEnabled")->load(std::memory_order_relaxed) >= 0.5f });

    for (std::size_t i = 0; i < pedalModEffects.size(); ++i)
    {
        pedalModEffects[i].prepare(sampleRate, getTotalNumOutputChannels());
        const auto& p = pedalModParameters[i];
        const auto value = [&p](std::size_t index, float fallback)
        {
            return p[index] != nullptr ? p[index]->load(std::memory_order_relaxed) : fallback;
        };
        pedalModEffects[i].setParameters({
            value(0, 0.8f), value(1, 50.0f) * 0.01f, 1.0f,
            value(3, 15.0f) * 0.01f, value(4, 70.0f) * 0.01f,
            value(5, 90.0f) * 0.01f, value(6, 0.0f) >= 0.5f
        });
    }
}

void UniversalFXEngineAudioProcessor::releaseResources()
{
    overdrive.reset();
    for (auto& fuzzSlot : fuzzSlotDSPs) fuzzSlot.reset();
    chorus.reset();
    hardClip.reset();
    for (auto& effect : pedalModEffects) effect.reset();
    aiTone.reset();
    cabinet.reset();
    parametricEQ.reset();
    compressor.reset();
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

    const auto publishOutputPeaks = [this, &buffer]() noexcept
    {
        float peaks[2] {};
        const int channels = juce::jmin(buffer.getNumChannels(), 2);
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto* samples = buffer.getReadPointer(channel);
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            {
                const float value = samples[sample];
                if (std::isfinite(value))
                    peaks[channel] = juce::jmax(peaks[channel], std::abs(value));
            }
        }

        const auto publishMaximum = [](std::atomic<float>& destination, float peak)
        {
            float previous = destination.load(std::memory_order_relaxed);
            while (previous < peak
                   && !destination.compare_exchange_weak(previous, peak,
                       std::memory_order_relaxed, std::memory_order_relaxed))
            {
            }
        };
        publishMaximum(outputPeakLeft, peaks[0]);
        publishMaximum(outputPeakRight, peaks[1]);

        const auto* left = channels > 0 ? buffer.getReadPointer(0) : nullptr;
        const auto* right = channels > 1 ? buffer.getReadPointer(1) : nullptr;
        auto writePosition = spectrumWriteCounter.load(std::memory_order_relaxed);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float value = left != nullptr ? left[sample] : 0.0f;
            if (right != nullptr)
                value = 0.5f * (value + right[sample]);
            if (!std::isfinite(value))
                value = 0.0f;
            value = juce::jlimit(-8.0f, 8.0f, value);
            spectrumSamples[static_cast<std::size_t>(writePosition % spectrumBufferSize)]
                .store(value, std::memory_order_relaxed);
            ++writePosition;
        }
        spectrumWriteCounter.store(writePosition, std::memory_order_release);
    };

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    // The chassis SWITCH is a true master bypass. Leaving the input buffer
    // untouched preserves the incoming signal while the UI powers down.
    if (masterEnabledParameter != nullptr
        && masterEnabledParameter->load(std::memory_order_relaxed) < 0.5f)
    {
        publishOutputPeaks(); // master bypass passes audio through; meter the pass-through signal
        return;
    }

    const ufx::OverdriveDSP::Parameters od {
        driveParameter != nullptr ? driveParameter->load(std::memory_order_relaxed) : 12.0f,
        toneParameter != nullptr ? toneParameter->load(std::memory_order_relaxed) : 0.65f,
        levelParameter != nullptr ? levelParameter->load(std::memory_order_relaxed) : 0.0f,
        1.0f,
        enabledParameter == nullptr || enabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        driveBassParameter != nullptr ? driveBassParameter->load(std::memory_order_relaxed) : 0.0f,
        driveMidParameter != nullptr ? driveMidParameter->load(std::memory_order_relaxed) : 0.0f,
        driveTrebleParameter != nullptr ? driveTrebleParameter->load(std::memory_order_relaxed) : 0.0f,
        driveBoostParameter != nullptr ? driveBoostParameter->load(std::memory_order_relaxed) : 6.0f,
        driveMidFrequencyParameter != nullptr ? driveMidFrequencyParameter->load(std::memory_order_relaxed) : 900.0f,
        driveGateParameter != nullptr ? driveGateParameter->load(std::memory_order_relaxed) : 0.0f,
        driveBoostEnabledParameter != nullptr && driveBoostEnabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        driveBoostPreParameter != nullptr && driveBoostPreParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    overdrive.setParameters(od);

    const ufx::FuzzDSP::Parameters fuzzParams {
        fuzzDriveParameter != nullptr ? fuzzDriveParameter->load(std::memory_order_relaxed) : 24.0f,
        fuzzToneParameter != nullptr ? fuzzToneParameter->load(std::memory_order_relaxed) : 0.55f,
        fuzzLevelParameter != nullptr ? fuzzLevelParameter->load(std::memory_order_relaxed) : 0.0f,
        1.0f,
        fuzzEnabledParameter != nullptr && fuzzEnabledParameter->load(std::memory_order_relaxed) >= 0.5f,
        fuzzSiliconParameter != nullptr && fuzzSiliconParameter->load(std::memory_order_relaxed) >= 0.5f
            ? ufx::FuzzDSP::TransistorModel::silicon
            : ufx::FuzzDSP::TransistorModel::germanium
    };
    for (auto& fuzzSlot : fuzzSlotDSPs)
        fuzzSlot.setParameters(fuzzParams);

    const ufx::ChorusDSP::Parameters chorusParams {
        chorusRateParameter != nullptr ? chorusRateParameter->load(std::memory_order_relaxed) : 0.8f,
        chorusDepthParameter != nullptr ? chorusDepthParameter->load(std::memory_order_relaxed) * 0.01f : 0.5f,
        1.0f,
        chorusFeedbackParameter != nullptr ? chorusFeedbackParameter->load(std::memory_order_relaxed) * 0.01f : 0.12f,
        chorusToneParameter != nullptr ? chorusToneParameter->load(std::memory_order_relaxed) * 0.01f : 0.7f,
        chorusWidthParameter != nullptr ? chorusWidthParameter->load(std::memory_order_relaxed) * 0.01f : 0.9f,
        chorusEnabledParameter != nullptr && chorusEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    chorus.setParameters(chorusParams);

    const ufx::HardClipDSP::Parameters clipParams {
        clipInputGainParameter != nullptr ? clipInputGainParameter->load(std::memory_order_relaxed) : 6.0f,
        clipThresholdParameter != nullptr ? clipThresholdParameter->load(std::memory_order_relaxed) : 0.72f,
        clipLevelParameter != nullptr ? clipLevelParameter->load(std::memory_order_relaxed) : -2.0f,
        1.0f,
        clipEnabledParameter != nullptr && clipEnabledParameter->load(std::memory_order_relaxed) >= 0.5f
    };
    hardClip.setParameters(clipParams);

    const auto cabValue = [this](std::size_t i, float fallback)
    {
        return cabinetParameters[i] != nullptr
            ? cabinetParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    cabinet.setParameters({
        cabValue(0, 8.0f), cabValue(1, 75.0f), cabValue(2, 7500.0f),
        cabValue(3, 45.0f) * 0.01f, cabValue(4, 35.0f) * 0.01f,
        cabValue(5, 50.0f) * 0.01f, cabValue(6, 0.0f),
        1.0f, cabValue(8, 0.0f) >= 0.5f,
        cabValue(9, 0.0f), cabValue(10, 0.0f),
        cabValue(11, 35.0f) * 0.01f, cabValue(12, 65.0f) * 0.01f,
        cabValue(13, 1.0f) >= 0.5f, cabValue(14, 1.0f) >= 0.5f
    });
    const auto eqValue = [this](std::size_t i, float fallback)
    {
        return eqParameters[i] != nullptr
            ? eqParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    parametricEQ.setParameters({
        eqValue(0, 0.0f), eqValue(1, 0.0f), eqValue(2, 1000.0f),
        eqValue(3, 0.9f), eqValue(4, 0.0f), eqValue(5, 0.0f),
        1.0f, eqValue(7, 0.0f) >= 0.5f
    });
    const auto compValue = [this](std::size_t i, float fallback)
    {
        return compressorParameters[i] != nullptr
            ? compressorParameters[i]->load(std::memory_order_relaxed) : fallback;
    };
    compressor.setParameters({
        compValue(0, -18.0f), compValue(1, 3.0f), compValue(2, 10.0f),
        compValue(3, 100.0f), compValue(4, 6.0f), compValue(5, 0.0f),
        1.0f, compValue(7, 0.0f) >= 0.5f
    });

    for (std::size_t i = 0; i < pedalModEffects.size(); ++i)
    {
        const auto& p = pedalModParameters[i];
        const auto value = [&p](std::size_t index, float fallback)
        {
            return p[index] != nullptr ? p[index]->load(std::memory_order_relaxed) : fallback;
        };
        pedalModEffects[i].setParameters({
            value(0, 0.8f), value(1, 50.0f) * 0.01f, 1.0f,
            value(3, 15.0f) * 0.01f, value(4, 70.0f) * 0.01f,
            value(5, 90.0f) * 0.01f, value(6, 0.0f) >= 0.5f
        });
    }

    const auto aiValue = [this](std::size_t i, float fallback) { return aiToneParameters[i] != nullptr ? aiToneParameters[i]->load(std::memory_order_relaxed) : fallback; };
    aiTone.setParameters({ aiValue(0, 0.8f), aiValue(1, 50.0f) * 0.01f, aiValue(2, 50.0f) * 0.01f,
        static_cast<ufx::AiToneAT03DSP::Mode>(juce::jlimit(0, 10, juce::roundToInt(aiValue(3, 4.0f)))),
        static_cast<ufx::AiToneAT03DSP::Routing>(juce::jlimit(0, 1, juce::roundToInt(aiValue(4, 0.0f)))),
        parameters.getRawParameterValue("aitoneEnabled")->load(std::memory_order_relaxed) >= 0.5f });

    const int channelCount = juce::jmin(buffer.getNumChannels(), 2);
    const auto order = getEffectOrder();
    const auto activeMask = activeEffectMask.load(std::memory_order_relaxed);
    const auto enabledSlots = slotEnabledMask.load(std::memory_order_relaxed);
    const int chunkCapacity = juce::jmax(1, slotDryBuffer.getNumSamples());

    for (std::size_t slot = 0; slot < order.size(); ++slot)
    {
        if ((enabledSlots & static_cast<std::uint16_t>(1u << slot)) == 0) continue;
        const int effectIndex = order[slot];
        if (effectIndex < 0 || effectIndex >= 14
            || (activeMask & (1u << effectIndex)) == 0) continue;

        const float requestedMix = slotMixParameters[slot] != nullptr
            ? slotMixParameters[slot]->load(std::memory_order_relaxed) * 0.01f : 1.0f;
        auto& slotMix = slotMixSmoothers[slot];
        slotMix.setTargetValue(std::isfinite(requestedMix)
            ? juce::jlimit(0.0f, 1.0f, requestedMix) : 1.0f);

        // Process in preallocated chunks so an unexpectedly large host block
        // never forces an allocation on the audio thread.
        for (int start = 0; start < buffer.getNumSamples(); start += chunkCapacity)
        {
            const int count = juce::jmin(chunkCapacity, buffer.getNumSamples() - start);
            float* chunkChannels[2] {};
            for (int channel = 0; channel < channelCount; ++channel)
            {
                slotDryBuffer.copyFrom(channel, 0, buffer, channel, start, count);
                chunkChannels[channel] = buffer.getWritePointer(channel, start);
            }

            switch (effectIndex)
            {
                case 0: overdrive.processBlock(chunkChannels, channelCount, count); break;
                case 1: fuzzSlotDSPs[slot].processBlock(chunkChannels, channelCount, count); break;
                case 2: chorus.processBlock(chunkChannels, channelCount, count); break;
                case 3: hardClip.processBlock(chunkChannels, channelCount, count); break;
                case 4: case 5: case 6: case 7: case 8: case 9:
                    pedalModEffects[static_cast<std::size_t>(effectIndex - 4)].processBlock(
                        chunkChannels, channelCount, count);
                    break;
                case 10: cabinet.processBlock(chunkChannels, channelCount, count); break;
                case 11: parametricEQ.processBlock(chunkChannels, channelCount, count); break;
                case 12: compressor.processBlock(chunkChannels, channelCount, count); break;
                case 13: aiTone.processBlock(chunkChannels, channelCount, count); break;
                default: break;
            }

            for (int sample = 0; sample < count; ++sample)
            {
                const float mix = slotMix.getNextValue();
                for (int channel = 0; channel < channelCount; ++channel)
                {
                    const float dry = slotDryBuffer.getSample(channel, sample);
                    const float wet = buffer.getSample(channel, start + sample);
                    const float output = dry + (wet - dry) * mix;
                    buffer.setSample(channel, start + sample,
                        std::isfinite(output) ? output : dry);
                }
            }
        }
    }

    publishOutputPeaks();
}

bool UniversalFXEngineAudioProcessor::copyLatestSpectrumSamples(
    float* destination, int numSamples) const noexcept
{
    if (destination == nullptr || numSamples <= 0
        || numSamples > static_cast<int>(spectrumBufferSize))
        return false;

    std::fill(destination, destination + numSamples, 0.0f);
    const auto writePosition = spectrumWriteCounter.load(std::memory_order_acquire);
    const auto available = juce::jmin<std::uint64_t>(
        writePosition, static_cast<std::uint64_t>(spectrumBufferSize));
    const auto copyCount = juce::jmin<std::uint64_t>(
        static_cast<std::uint64_t>(numSamples), available);
    if (copyCount == 0)
        return false;

    const auto firstPosition = writePosition - copyCount;
    const auto leadingZeros = numSamples - static_cast<int>(copyCount);
    for (std::uint64_t i = 0; i < copyCount; ++i)
    {
        const auto index = static_cast<std::size_t>(
            (firstPosition + i) % spectrumBufferSize);
        destination[leadingZeros + static_cast<int>(i)] =
            spectrumSamples[index].load(std::memory_order_relaxed);
    }
    return true;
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
double UniversalFXEngineAudioProcessor::getTailLengthSeconds() const { return 2.5; }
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
    state.setProperty("oledFrameVisible", isOledFrameVisible(), nullptr);
    state.setProperty("workspaceMode", getWorkspaceMode(), nullptr);
    state.setProperty("customSkinData", getCustomSkinData(), nullptr);
    state.setProperty("effectOrderCode", static_cast<juce::int64>(effectOrderCode.load(std::memory_order_relaxed)), nullptr);
    state.setProperty("activeEffectMask", static_cast<int>(activeEffectMask.load(std::memory_order_relaxed)), nullptr);
    state.setProperty("slotEnabledMask", static_cast<int>(slotEnabledMask.load(std::memory_order_relaxed)), nullptr);
    for (int i = 0; i < 14; ++i)
        state.setProperty("pedalColor" + juce::String(i), getPedalColorId(i), nullptr);
    for (int i = 0; i < 9; ++i)
        state.setProperty("knobStyle" + juce::String(i), getKnobStyle(i), nullptr);
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void UniversalFXEngineAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // The largest supported embedded skin is 5 MiB (about 6.7 MiB in base64).
    // Bound the complete host state before asking JUCE to parse its XML payload.
    constexpr int maxStateBytes = 8 * 1024 * 1024;
    if (data == nullptr || sizeInBytes < 8 || sizeInBytes > maxStateBytes)
        return;

    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (!xml->hasTagName(parameters.state.getType().toString()))
            return;

        auto restoredState = juce::ValueTree::fromXml(*xml);
        const auto restoredSkin = normaliseUiSkinId(static_cast<int>(
            restoredState.getProperty("uiSkinId", getUiSkinId())));
        const auto restoredScale = normaliseUiScalePercent(static_cast<int>(
            restoredState.getProperty("uiScalePercent", getUiScalePercent())));
        const auto restoredOledFrameVisible = static_cast<bool>(
            restoredState.getProperty("oledFrameVisible", isOledFrameVisible()));
        const auto restoredWorkspaceMode = juce::jlimit(1, 2, static_cast<int>(
            restoredState.getProperty("workspaceMode", 1)));
        const auto requestedOrderCode = static_cast<std::uint64_t>(
            std::max<juce::int64>(static_cast<juce::int64>(0),
                restoredState.getProperty("effectOrderCode").toString().getLargeIntValue()));
        const auto restoredOrderCode = gbdv::state::normalisePedalOrderCode(requestedOrderCode);
        const auto restoredMask = static_cast<std::uint32_t>(
            static_cast<int>(restoredState.getProperty(
                "activeEffectMask", static_cast<int>(activeEffectMask.load())))) & 0x3fffu;
        const auto restoredSlotMask = static_cast<std::uint16_t>(
            static_cast<unsigned int>(static_cast<int>(
                restoredState.getProperty("slotEnabledMask", 0x03ff))) & 0x03ffu);

        const auto restoredCustomSkinData = restoredState.getProperty("customSkinData").toString();
        juce::String validatedCustomSkinData;
        if (restoredCustomSkinData.length() <= 7 * 1024 * 1024)
        {
            juce::MemoryBlock decodedSkin;
            if (restoredCustomSkinData.isEmpty()
                || (decodedSkin.fromBase64Encoding(restoredCustomSkinData)
                    && decodedSkin.getSize() <= SkinImageSafety::maxFileBytes
                    && SkinImageSafety::isSafeData(decodedSkin.getData(), decodedSkin.getSize())))
                validatedCustomSkinData = restoredCustomSkinData;
        }

        // Replace the APVTS tree first so host automation parameters are restored
        // from the project. The non-parameter UI/chain state below is then
        // normalised without writing project-specific values into global prefs.

        parameters.replaceState(restoredState);

        migrateLegacyEffectMixToSlots(
            gbdv::state::decodePedalOrder(restoredOrderCode), restoredMask);

        {
            const juce::ScopedLock lock(customSkinDataLock);
            customSkinDataBase64 = validatedCustomSkinData;
        }

        uiSkinId.store(restoredSkin, std::memory_order_relaxed);
        uiScalePercent.store(restoredScale, std::memory_order_relaxed);
        oledFrameVisible.store(restoredOledFrameVisible, std::memory_order_relaxed);
        workspaceMode.store(restoredWorkspaceMode, std::memory_order_relaxed);
        effectOrderCode.store(restoredOrderCode, std::memory_order_relaxed);
        activeEffectMask.store(restoredMask, std::memory_order_relaxed);
        slotEnabledMask.store(restoredSlotMask, std::memory_order_relaxed);
        normalisePedalChainLayout(false, false);

        parameters.state.setProperty("uiSkinId", restoredSkin, nullptr);
        parameters.state.setProperty("uiScalePercent", restoredScale, nullptr);
        parameters.state.setProperty("oledFrameVisible", restoredOledFrameVisible, nullptr);
        parameters.state.setProperty("workspaceMode", restoredWorkspaceMode, nullptr);
        parameters.state.setProperty("customSkinData", validatedCustomSkinData, nullptr);
        parameters.state.setProperty("effectOrderCode",
            static_cast<juce::int64>(effectOrderCode.load(std::memory_order_relaxed)), nullptr);
        parameters.state.setProperty("activeEffectMask", static_cast<int>(activeEffectMask.load(std::memory_order_relaxed)), nullptr);
        parameters.state.setProperty("slotEnabledMask", static_cast<int>(slotEnabledMask.load(std::memory_order_relaxed)), nullptr);

        for (int i = 0; i < 9; ++i)
        {
            const int style = juce::jlimit(0, 13, static_cast<int>(
                restoredState.getProperty("knobStyle" + juce::String(i), 0)));
            knobStyleIds[static_cast<std::size_t>(i)].store(style, std::memory_order_relaxed);
            parameters.state.setProperty("knobStyle" + juce::String(i), style, nullptr);
        }

        // Keep legacy projects coherent when their chain mask and per-effect
        // enable parameters disagree. Do not notify the host during restoration.
        static constexpr std::array<const char*, 14> enableIds {
            "enabled", "fuzzEnabled", "chorusEnabled", "clipEnabled",
            "phaserEnabled", "ringEnabled", "flangerEnabled", "tremoloEnabled",
            "vibratoEnabled", "delayEnabled", "cabEnabled", "eqEnabled", "compressorEnabled", "aitoneEnabled"
        };
        for (int i = 0; i < static_cast<int>(enableIds.size()); ++i)
            if (auto* parameter = parameters.getParameter(enableIds[static_cast<std::size_t>(i)]))
                parameter->setValue((activeEffectMask.load(std::memory_order_relaxed) & (1u << i)) != 0u
                    ? 1.0f : 0.0f);

        for (int i = 0; i < 14; ++i)
        {
            const int colour = juce::jlimit(1, 8, static_cast<int>(
                restoredState.getProperty("pedalColor" + juce::String(i),
                                          getPedalColorId(i))));
            pedalColorIds[static_cast<std::size_t>(i)].store(colour, std::memory_order_relaxed);
            parameters.state.setProperty("pedalColor" + juce::String(i), colour, nullptr);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UniversalFXEngineAudioProcessor();
}
