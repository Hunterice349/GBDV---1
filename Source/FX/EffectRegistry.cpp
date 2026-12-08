#include "EffectRegistry.h"

#include <array>

namespace ufx
{
namespace
{
constexpr std::array<EffectDescriptor, 14> catalogue {{
    { "fx.drive.overdrive", "Overdrive", "Drive", "Waveshaper", "drive guitar rock blues punk metalcore", "Dynamic overdrive with controllable soft saturation.", EffectStatus::tested },
    { "fx.drive.fuzz", "Fuzz", "Drive", "Nonlinear waveshaper", "fuzz guitar doom stoner grunge shoegaze noise", "Dense harmonic distortion with an aggressive character.", EffectStatus::tested },
    { "fx.drive.hard-clip", "Hard Clip", "Drive", "Hard clipping", "clipper distortion digital trap metal loud", "Hard clipping for controlled peak shaping.", EffectStatus::planned },
    { "fx.amp.cabinet", "Cabinet Simulator", "Amp & Cabinet", "Cabinet convolution / filtering", "cabinet cab impulse response guitar amp metalcore", "Speaker cabinet and microphone coloration; optional IR packs.", EffectStatus::planned },
    { "fx.mod.chorus", "Chorus", "Modulation", "Modulated delay", "chorus modulation wide dream pop gothic shoegaze", "Modulated short delay for width and movement.", EffectStatus::planned },
    { "fx.mod.phaser", "Phaser", "Modulation", "All-pass modulation", "phaser modulation sweep psychedelic alternative", "Moving all-pass filtering with controllable feedback.", EffectStatus::planned },
    { "fx.time.delay", "Delay", "Time & Space", "Delay line", "delay echo tape dub vaporwave darkwave", "Tempo-capable delay with feedback and tone controls.", EffectStatus::planned },
    { "fx.space.reverb", "Reverb", "Time & Space", "Algorithmic reverberation", "reverb room hall plate gothic dreamcore ambient", "Algorithmic room and space simulation.", EffectStatus::planned },
    { "fx.dynamics.compressor", "Compressor", "Dynamics", "Dynamics processor", "compressor dynamics vocal bass punch mastering", "Level control with attack, release, ratio and knee.", EffectStatus::planned },
    { "fx.stereo.width", "Stereo Width", "Stereo", "Mid-side processing", "stereo width imaging wide space mix mastering", "Stereo image control with mono-compatibility safeguards.", EffectStatus::planned },
    { "fx.vocal.pitch", "Vocal Pitch", "Vocal", "Pitch correction / shifting", "vocal autotune pitch correction singer trap pop", "Pitch processing; dedicated high-quality DSP is a later stage.", EffectStatus::planned },
    { "fx.vocal.formant", "Vocal Formant", "Vocal", "Formant processing", "vocal formant gender voice male female character", "Voice-character transformation independent of simple pitch shifting.", EffectStatus::planned },
    { "fx.vocal.vocoder", "Vocoder", "Vocal", "Band-based modulation", "vocoder robot synthetic voice electronic", "Carrier/modulator vocal effect requiring routing support.", EffectStatus::planned },
    { "fx.restoration.denoise", "Noise Reduction", "Restoration", "Noise estimation / reduction", "denoise hiss hum recording cleanup restoration", "Noise reduction; advanced spectral processing may use optional resources.", EffectStatus::planned }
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
    if (query.empty())
        return true;

    if (query.size() > text.size())
        return false;

    for (std::size_t start = 0; start <= text.size() - query.size(); ++start)
    {
        bool matches = true;

        for (std::size_t index = 0; index < query.size(); ++index)
        {
            if (asciiLower(text[start + index]) != asciiLower(query[index]))
            {
                matches = false;
                break;
            }
        }

        if (matches)
            return true;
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
        while (position < query.size() && isAsciiWhitespace(query[position]))
            ++position;

        const auto tokenStart = position;

        while (position < query.size() && !isAsciiWhitespace(query[position]))
            ++position;

        if (tokenStart == position)
            continue;

        foundToken = true;
        if (!matchesToken(effect, query.substr(tokenStart, position - tokenStart)))
            return false;
    }

    // An empty or whitespace-only query intentionally returns the full catalogue.
    return foundToken || query.empty()
        || [&query]() noexcept
        {
            for (const auto character : query)
                if (!isAsciiWhitespace(character))
                    return false;
            return true;
        }();
}

std::size_t searchEffectsImpl(
    std::string_view query,
    const EffectStatus* requiredStatus,
    std::span<const EffectDescriptor*> results) noexcept
{
    std::size_t written = 0;

    for (const auto& effect : catalogue)
    {
        if (requiredStatus != nullptr && effect.status != *requiredStatus)
            continue;

        if (!matchesQuery(effect, query))
            continue;

        if (written >= results.size())
            break;

        results[written++] = &effect;
    }

    return written;
}
} // namespace

std::span<const EffectDescriptor> getEffectCatalogue() noexcept
{
    return catalogue;
}

const EffectDescriptor* findEffectById(std::string_view id) noexcept
{
    for (const auto& effect : catalogue)
        if (effect.id == id)
            return &effect;

    return nullptr;
}

std::size_t searchEffects(
    std::string_view query,
    std::span<const EffectDescriptor*> results) noexcept
{
    return searchEffectsImpl(query, nullptr, results);
}

std::size_t searchEffects(
    std::string_view query,
    EffectStatus requiredStatus,
    std::span<const EffectDescriptor*> results) noexcept
{
    return searchEffectsImpl(query, &requiredStatus, results);
}

bool isEffectAvailable(const EffectDescriptor& effect) noexcept
{
    return effect.status == EffectStatus::implemented
        || effect.status == EffectStatus::tested;
}
} // namespace ufx
