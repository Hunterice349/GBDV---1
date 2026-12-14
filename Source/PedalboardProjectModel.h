#pragma once

#include "PedalChainModel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gbdv::board
{
inline constexpr std::size_t mixBusCount = 2;
inline constexpr std::size_t maximumBoardNameLength = 48;
inline constexpr std::uint32_t projectVersion = 1;

struct MixBus
{
    float mixPercent = 100.0f;
    bool enabled = true;
};

struct PedalboardProject
{
    std::array<char, maximumBoardNameLength> name { 'U', 'n', 't', 'i', 't', 'l', 'e', 'd', '\0' };
    chain::PedalChain chain {};
    std::array<MixBus, mixBusCount> mixBuses {};
    std::uint32_t version = projectVersion;
};

inline std::string_view getName(const PedalboardProject& project) noexcept
{
    const auto end = std::find(project.name.begin(), project.name.end(), '\0');
    return { project.name.data(), static_cast<std::size_t>(end - project.name.begin()) };
}

inline bool setName(PedalboardProject& project, std::string_view name) noexcept
{
    if (name.empty() || name.size() >= maximumBoardNameLength)
        return false;
    project.name.fill('\0');
    std::copy(name.begin(), name.end(), project.name.begin());
    return true;
}

inline bool isValid(const PedalboardProject& project) noexcept
{
    if (project.version != projectVersion || getName(project).empty()
        || getName(project).size() >= maximumBoardNameLength
        || !chain::isValid(project.chain))
        return false;

    for (const auto& bus : project.mixBuses)
        if (!std::isfinite(bus.mixPercent)
            || bus.mixPercent < 0.0f || bus.mixPercent > 100.0f)
            return false;

    return true;
}

inline bool setMix(PedalboardProject& project, std::size_t busIndex, float mixPercent) noexcept
{
    if (project.version != projectVersion || busIndex >= mixBusCount
        || !std::isfinite(mixPercent))
        return false;
    project.mixBuses[busIndex].mixPercent = std::clamp(mixPercent, 0.0f, 100.0f);
    return true;
}

inline bool setEnabled(PedalboardProject& project, std::size_t busIndex, bool enabled) noexcept
{
    if (project.version != projectVersion || busIndex >= mixBusCount)
        return false;
    project.mixBuses[busIndex].enabled = enabled;
    return true;
}

// Pure, allocation-free equal-power-safe linear blend for a single sample.
// A disabled bus is a transparent bypass; callers retain the dry path.
inline float processMixBus(const MixBus& bus, float dry, float wet) noexcept
{
    if (!std::isfinite(dry)) dry = 0.0f;
    if (!std::isfinite(wet)) wet = 0.0f;
    if (!bus.enabled)
        return dry;

    const float mix = std::isfinite(bus.mixPercent)
        ? std::clamp(bus.mixPercent, 0.0f, 100.0f) * 0.01f
        : 1.0f;
    const float output = dry * (1.0f - mix) + wet * mix;
    return std::isfinite(output) ? output : 0.0f;
}
} // namespace gbdv::board
