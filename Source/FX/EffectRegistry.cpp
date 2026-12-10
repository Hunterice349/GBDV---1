#include "EffectRegistry.h"

#include <array>

namespace ufx
{
namespace
{
constexpr std::array<EffectDescriptor, 20> catalogue {{
    { "fx.drive.overdrive", "Overdrive", "Drive", "Waveshaper", "drive guitar rock blues punk metalcore", "Dynamic overdrive with controllable soft saturation.", EffectStatus::tested },
    { "fx.drive.fuzz", "Fuzz", "Drive", "Nonlinear waveshaper", "fuzz guitar doom stoner grunge shoegaze noise", "Dense harmonic distortion with an aggressive character.", EffectStatus::tested },
    { "fx.drive.hard-clip", "Hard Clip", "Drive", "Hard clipping", "clipper distortion digital trap metal loud", "Symmetrical hard clipping with input drive, threshold, output and dry/wet mix.", EffectStatus::implemented },
    { "fx.amp.cabinet", "Amp & Dual Cabinet", "Amp & Cabinet", "Preamp saturation / dual-mic speaker filtering", "cabinet cab speaker low cut high cut presence dual microphone amp drive stereo guitar metalcore", "Amp and cabinet processor with two distinct microphone voicings, blend, position, speaker filtering and preamp saturation.", EffectStatus::implemented },
    { "fx.mod.chorus", "Chorus", "Modulation", "Modulated delay", "chorus modulation wide dream pop gothic shoegaze", "Stereo modulated delay with independent channel motion, Rate, Depth and MIX.", EffectStatus::implemented },
    { "fx.mod.phaser", "Phaser", "Modulation", "All-pass modulation", "phaser modulation sweep psychedelic alternative", "Moving all-pass filtering with controllable feedback.", EffectStatus::implemented },
    { "fx.mod.ring-mod", "Ring Modulator", "Modulation", "Ring modulation", "ring modulator metallic bell sci-fi industrial electronic", "Carrier-frequency ring modulation for metallic and inharmonic tones.", EffectStatus::implemented },
    { "fx.mod.flanger", "Flanger", "Modulation", "Short modulated delay", "flanger jet sweep psychedelic rock shoegaze", "Short modulated delay with adjustable rate, depth, feedback and stereo motion.", EffectStatus::implemented },
    { "fx.mod.tremolo", "Tremolo", "Modulation", "Amplitude modulation", "tremolo pulse vintage surf indie", "LFO amplitude modulation with adjustable depth and stereo phase offset.", EffectStatus::implemented },
    { "fx.mod.vibrato", "Vibrato", "Modulation", "Pitch-modulated delay", "vibrato pitch wobble tape vintage shoegaze", "Variable-delay pitch modulation with adjustable rate, depth and stereo motion.", EffectStatus::implemented },
    { "fx.time.delay", "Delay", "Time & Space", "Delay line", "delay echo tape dub vaporwave darkwave", "Stereo delay line with adjustable time, feedback, tone and wet/dry mix.", EffectStatus::implemented },
    { "fx.eq.parametric", "Parametric EQ", "Tone & Mastering", "Parametric filters", "equalizer eq tone shaping mixing mastering guitar vocal", "Multi-band parametric equaliser with frequency, gain, Q and output controls.", EffectStatus::implemented },
    { "fx.space.reverb", "Reverb", "Time & Space", "Algorithmic reverberation", "reverb room hall plate gothic dreamcore ambient", "Algorithmic room and space simulation.", EffectStatus::planned },
    { "fx.dynamics.compressor", "Compressor", "Dynamics", "Feed-forward linked-stereo dynamics processor", "compressor dynamics vocal bass punch mastering attack release ratio knee", "Linked-stereo compressor with threshold, ratio, attack, release, soft knee, makeup gain and parallel mix.", EffectStatus::implemented },
    { "fx.stereo.width", "Stereo Width", "Stereo", "Mid-side processing", "stereo width imaging wide space mix mastering", "Stereo image control with mono-compatibility safeguards.", EffectStatus::planned },
    { "fx.vocal.pitch", "Vocal Pitch", "Vocal", "Pitch correction / shifting", "vocal autotune pitch correction singer trap pop", "Pitch processing; dedicated high-quality DSP is a later stage.", EffectStatus::planned },
    { "fx.vocal.formant", "Vocal Formant", "Vocal", "Formant processing", "vocal formant gender voice male female character", "Voice-character transformation independent of simple pitch shifting.", EffectStatus::planned },
    { "fx.vocal.vocoder", "Vocoder", "Vocal", "Band-based modulation", "vocoder robot synthetic voice electronic", "Carrier/modulator vocal effect requiring routing support.", EffectStatus::planned },
    { "fx.restoration.denoise", "Noise Reduction", "Restoration", "Noise estimation / reduction", "denoise hiss hum recording cleanup restoration", "Noise reduction; advanced spectral processing may use optional resources.", EffectStatus::planned },
    { "fx.dynamics.limiter", "Limiter", "Dynamics", "Peak limiting", "limiter peak safety loudness mastering", "Output peak control with ceiling, release and input gain.", EffectStatus::planned }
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
