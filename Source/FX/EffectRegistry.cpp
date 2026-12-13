#include "EffectRegistry.h"

#include <array>

namespace ufx
{
namespace
{
// The factory library is intentionally restricted to the 32 devices recorded
// in the user's Pedal Skins archive. Drive, Fuzz and the core AT-03 modes are
// insertable; remaining devices stay unavailable until their DSP and controls
// are implemented and validated.
constexpr std::array<EffectDescriptor, 32> catalogue {{
    { "fx.dynamics.adsr-pigtronix", "Pigtronix Attack Sustain", "DYNAMICS", "Envelope / sustain processor", "ADSR attack sustain envelope guitar", "Archive model: Pigtronix Attack Sustain. Dedicated envelope and sustain DSP is not yet available.", EffectStatus::planned },
    { "fx.amp.nux-amp-academy", "NUX Amp Academy NGS-6", "AMP / CAB", "Amp modeller", "amp academy amplifier cabinet NUX", "Archive model: NUX Amp Academy NGS-6. Dedicated amp-model architecture and state handling are not yet available.", EffectStatus::planned },
    { "fx.amp.sansamp-bass-driver", "Tech 21 SansAmp Bass Driver DI", "AMP / CAB", "Bass preamp / cabinet voicing", "bass amp sansamp bass driver DI Tech 21", "Archive model: Tech 21 SansAmp Bass Driver DI. Dedicated bass preamp voicing is not yet available.", EffectStatus::planned },
    { "fx.vocal.mooer-autuner", "Mooer MVP1 Autuner", "VOCAL", "Pitch correction", "autotune pitch correction Mooer MVP1", "Archive model: Mooer MVP1 Autuner. Dedicated pitch detection and correction are not yet available.", EffectStatus::planned },
    { "fx.mod.aitone-at03", "AiTone AT-03 Modulation", "MODULATION", "10-mode modulation pedal", "chorus tremolo flanger phaser vibrato phase liquid auto-wah slow ring lo-bit AiTone AT-03", "Ten selectable DSP modes: Chorus, Tremolo, Flanger, Phaser, Vibrato, Phase, Liquid, Auto-Wah, Slow Ring and Lo-Bit.", EffectStatus::implemented },
    { "fx.dynamics.warm-audio-pedal76", "Warm Audio Pedal76", "DYNAMICS", "FET compressor", "compressor FET 1176 Warm Audio Pedal76", "Archive model: Warm Audio Pedal76. Dedicated FET-style compression is not yet available.", EffectStatus::planned },
    { "fx.time.boss-dd8", "BOSS DD-8", "TIME / SPACE", "Digital delay", "delay echo BOSS DD8", "Archive model: BOSS DD-8. Dedicated delay modes and control mapping are not yet available.", EffectStatus::planned },
    { "fx.time.boss-dd200", "BOSS DD-200", "TIME / SPACE", "Multi-mode digital delay", "delay echo BOSS DD200", "Archive model: BOSS DD-200. Dedicated multi-mode delay DSP is not yet available.", EffectStatus::planned },
    { "fx.drive.afot-metal", "AFOT Metal", "DRIVE", "High-gain distortion", "distortion metal AFOT", "Archive model: AFOT Metal. The exact circuit and control mapping require verification before implementation.", EffectStatus::planned },
    { "fx.drive.overdrive", "Empress Drive", "DRIVE", "Overdrive", "drive guitar Empress overdrive", "Archive model: Empress Drive. Existing pedal face and working control mapping are retained.", EffectStatus::tested },
    { "fx.drive.ibanez-ts9", "Ibanez TS9", "DRIVE", "Op-amp overdrive", "drive overdrive tube screamer Ibanez TS9", "Archive model: Ibanez TS9. Dedicated circuit-inspired clipping, tone network and controls are not yet available.", EffectStatus::planned },
    { "fx.drive.wampler-tumnus", "Wampler Tumnus", "DRIVE", "Transparent overdrive", "drive overdrive boost klon Wampler Tumnus", "Archive model: Wampler Tumnus. Dedicated circuit-inspired clipping and controls are not yet available.", EffectStatus::planned },
    { "fx.eq.mxr-six-band", "MXR Six Band EQ", "TONE / MASTERING", "Six-band graphic equalizer", "EQ equalizer MXR six band", "Archive model: MXR Six Band EQ. The six frequency bands and output stage require dedicated mapping.", EffectStatus::planned },
    { "fx.time.ehx-freeze", "Electro-Harmonix Freeze", "TIME / SPACE", "Infinite sustain sampler", "freeze sustain hold drone Electro Harmonix", "Archive model: Electro-Harmonix Freeze. Dedicated capture, hold and release behavior is not yet available.", EffectStatus::planned },
    { "fx.filter.moog-mf101", "Moog MF-101", "FILTER", "Resonant ladder low-pass filter", "filter low pass resonance Moog MF101", "Archive model: Moog MF-101. Dedicated resonant filter behavior and envelope control are not yet available.", EffectStatus::planned },
    { "fx.drive.fuzz", "Dunlop Fuzz Face Mini", "DRIVE", "Transistor fuzz", "fuzz guitar germanium silicon Dunlop Fuzz Face Mini", "Archive model: Dunlop Fuzz Face Mini. Existing pedal face and working control mapping are retained.", EffectStatus::tested },
    { "fx.drive.ehx-soul-food", "Electro-Harmonix Soul Food", "DRIVE", "Transparent overdrive", "drive overdrive boost Electro Harmonix Soul Food", "Archive model: Electro-Harmonix Soul Food. Dedicated circuit-inspired clipping and controls are not yet available.", EffectStatus::planned },
    { "fx.drive.ehx-nano-big-muff", "Electro-Harmonix Nano Big Muff", "DRIVE", "Multi-stage fuzz", "fuzz distortion sustain Electro Harmonix Big Muff", "Archive model: Electro-Harmonix Nano Big Muff. Dedicated multi-stage fuzz behavior is not yet available.", EffectStatus::planned },
    { "fx.pitch.mooer-harmonier", "Mooer MVP2 Harmonier", "PITCH", "Harmony processor", "harmonizer harmony pitch Mooer MVP2", "Archive model: Mooer MVP2 Harmonier. Dedicated voice and harmony tracking are not yet available.", EffectStatus::planned },
    { "fx.time.mooer-loopation", "Mooer MVP3 Loopation", "TIME / SPACE", "Audio looper", "looper loop record playback Mooer MVP3", "Archive model: Mooer MVP3 Loopation. Recording, playback and loop-state management are not yet available.", EffectStatus::planned },
    { "fx.drive.mxr-octavio", "MXR Octavio Fuzz", "DRIVE", "Octave-up fuzz", "octave fuzz Octavio MXR", "Archive model: MXR Octavio Fuzz. Dedicated octave generation and fuzz stages are not yet available.", EffectStatus::planned },
    { "fx.pitch.ehx-pitch-fork-plus", "Electro-Harmonix Pitch Fork+", "PITCH", "Polyphonic pitch shifter", "pitch shifter octave transpose Electro Harmonix", "Archive model: Electro-Harmonix Pitch Fork+. Dedicated polyphonic pitch shifting is not yet available.", EffectStatus::planned },
    { "fx.space.boss-rv6", "BOSS RV-6", "TIME / SPACE", "Digital reverb", "reverb room hall plate BOSS RV6", "Archive model: BOSS RV-6. Dedicated reverb algorithms and controls are not yet available.", EffectStatus::planned },
    { "fx.space.boss-rv500", "BOSS RV-500", "TIME / SPACE", "Multi-algorithm reverb", "reverb hall plate spring shimmer BOSS RV500", "Archive model: BOSS RV-500. Dedicated multi-algorithm reverb DSP is not yet available.", EffectStatus::planned },
    { "fx.space.strymon-bigsky-mx", "Strymon BigSky MX", "TIME / SPACE", "High-end algorithmic reverb", "reverb ambient shimmer cloud Strymon BigSky MX", "Archive model: Strymon BigSky MX. Dedicated high-quality reverb algorithms are not yet available.", EffectStatus::planned },
    { "fx.mod.moog-mf102", "Moog MF-102 Ring Modulator", "MODULATION", "Analog ring modulation", "ring modulator carrier oscillator Moog MF102", "Archive model: Moog MF-102. Dedicated oscillator, carrier and analog-style modulation controls are not yet available.", EffectStatus::planned },
    { "fx.synth.boss-sy1", "BOSS SY-1", "SYNTH", "Polyphonic guitar synthesizer", "synth guitar oscillator BOSS SY1", "Archive model: BOSS SY-1. Dedicated synthesis voices and tracking are not yet available.", EffectStatus::planned },
    { "fx.mod.boss-sl2", "BOSS SL-2 Slicer", "MODULATION", "Patterned amplitude slicer", "slicer tremolo rhythmic gate BOSS SL2", "Archive model: BOSS SL-2 Slicer. Dedicated rhythmic patterns and synchronization are not yet available.", EffectStatus::planned },
    { "fx.utility.boss-tu3", "BOSS TU-3", "TONE / MASTERING", "Instrument tuner", "tuner tuning pitch reference BOSS TU3", "Archive model: BOSS TU-3. Tuning analysis and display are not yet available.", EffectStatus::planned },
    { "fx.vocal.boss-vo1", "BOSS VO-1", "VOCAL", "Vocoder / voice processor", "vocoder talkbox voice BOSS VO1", "Archive model: BOSS VO-1. Dedicated voice input routing and vocoder DSP are not yet available.", EffectStatus::planned },
    { "fx.synth.moog-mf107", "Moog MF-107 FreqBox", "SYNTH", "Oscillator / envelope modulation", "FreqBox oscillator synth Moog MF107", "Archive model: Moog MF-107 FreqBox. Dedicated oscillator tracking and modulation are not yet available.", EffectStatus::planned },
    { "fx.filter.dunlop-crybaby", "Dunlop Cry Baby GCB-95", "FILTER", "Wah filter", "wah wah filter Cry Baby Dunlop GCB95", "Archive model: Dunlop Cry Baby GCB-95. Dedicated pedal-position control and wah filter response are not yet available.", EffectStatus::planned }
}};

constexpr char asciiLower(char value) noexcept
{
    return value >= 'A' && value <= 'Z'
        ? static_cast<char>(value - 'A' + 'a')
        : value;
}

constexpr bool isAsciiWhitespace(char value) noexcept
{
    return value == ' ' || value == '\t' || value == '\n'
        || value == '\r' || value == '\f' || value == '\v';
}

bool containsIgnoreCase(std::string_view text, std::string_view query) noexcept
{
    if (query.empty()) return true;
    if (query.size() > text.size()) return false;
    for (std::size_t start = 0; start <= text.size() - query.size(); ++start)
    {
        bool matches = true;
        for (std::size_t index = 0; index < query.size(); ++index)
            if (asciiLower(text[start + index]) != asciiLower(query[index]))
            {
                matches = false;
                break;
            }
        if (matches) return true;
    }
    return false;
}

bool matchesToken(const EffectDescriptor& effect, std::string_view token) noexcept
{
    return containsIgnoreCase(effect.id, token)
        || containsIgnoreCase(effect.name, token)
        || containsIgnoreCase(effect.category, token)
        || containsIgnoreCase(effect.algorithmFamily, token)
        || containsIgnoreCase(effect.tags, token)
        || containsIgnoreCase(effect.description, token);
}

bool matchesQuery(const EffectDescriptor& effect, std::string_view query) noexcept
{
    std::size_t position = 0;
    bool foundToken = false;
    while (position < query.size())
    {
        while (position < query.size() && isAsciiWhitespace(query[position])) ++position;
        const auto tokenStart = position;
        while (position < query.size() && !isAsciiWhitespace(query[position])) ++position;
        if (tokenStart == position) continue;
        foundToken = true;
        if (!matchesToken(effect, query.substr(tokenStart, position - tokenStart)))
            return false;
    }
    if (foundToken || query.empty()) return true;
    for (const auto character : query)
        if (!isAsciiWhitespace(character)) return false;
    return true;
}

std::size_t searchEffectsImpl(
    std::string_view query, const EffectStatus* requiredStatus,
    std::span<const EffectDescriptor*> results) noexcept
{
    std::size_t written = 0;
    for (const auto& effect : catalogue)
    {
        if (requiredStatus != nullptr && effect.status != *requiredStatus) continue;
        if (!matchesQuery(effect, query)) continue;
        if (written >= results.size()) break;
        results[written++] = &effect;
    }
    return written;
}

bool isFirstCategory(std::size_t index) noexcept
{
    for (std::size_t previous = 0; previous < index; ++previous)
        if (catalogue[previous].category == catalogue[index].category)
            return false;
    return true;
}

std::string_view categoryAt(std::size_t requestedIndex) noexcept
{
    std::size_t categoryIndex = 0;
    for (std::size_t index = 0; index < catalogue.size(); ++index)
    {
        if (!isFirstCategory(index))
            continue;
        if (categoryIndex++ == requestedIndex)
            return catalogue[index].category;
    }
    return {};
}
}

std::span<const EffectDescriptor> getEffectCatalogue() noexcept { return catalogue; }

std::size_t getLibraryCategoryCount() noexcept
{
    std::size_t count = 0;
    for (std::size_t index = 0; index < catalogue.size(); ++index)
        if (isFirstCategory(index))
            ++count;
    return count;
}

std::size_t getLibraryNavigationEntryCount() noexcept
{
    return catalogue.size() + getLibraryCategoryCount();
}

bool getLibraryNavigationEntry(
    std::size_t position,
    LibraryNavigationEntry& result) noexcept
{
    if (position >= getLibraryNavigationEntryCount())
        return false;

    std::size_t cursor = 0;
    for (std::size_t categoryIndex = 0;
         categoryIndex < getLibraryCategoryCount(); ++categoryIndex)
    {
        const auto category = categoryAt(categoryIndex);
        if (position == cursor)
        {
            result = { LibraryEntryKind::category, category, nullptr,
                       categoryIndex, 0 };
            return true;
        }
        ++cursor;

        std::size_t itemIndex = 0;
        for (const auto& effect : catalogue)
        {
            if (effect.category != category)
                continue;
            if (position == cursor)
            {
                result = { LibraryEntryKind::effect, category, &effect,
                           categoryIndex, itemIndex };
                return true;
            }
            ++cursor;
            ++itemIndex;
        }
    }
    return false;
}

const EffectDescriptor* findEffectById(std::string_view id) noexcept
{
    for (const auto& effect : catalogue)
        if (effect.id == id) return &effect;
    return nullptr;
}

std::size_t searchEffects(std::string_view query,
                          std::span<const EffectDescriptor*> results) noexcept
{
    return searchEffectsImpl(query, nullptr, results);
}

std::size_t searchEffects(std::string_view query, EffectStatus requiredStatus,
                          std::span<const EffectDescriptor*> results) noexcept
{
    return searchEffectsImpl(query, &requiredStatus, results);
}

bool isEffectAvailable(const EffectDescriptor& effect) noexcept
{
    return effect.status == EffectStatus::implemented || effect.status == EffectStatus::tested;
}
} // namespace ufx
