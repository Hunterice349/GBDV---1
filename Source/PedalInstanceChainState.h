#pragma once

#include "PedalInstanceChain.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

namespace gbdv::instances::state
{
inline constexpr std::uint8_t formatVersion = 1;
inline constexpr std::size_t encodedSize = 114;
using EncodedChain = std::array<std::uint8_t, encodedSize>;

namespace detail
{
inline void writeU32(EncodedChain& out, std::size_t offset, std::uint32_t value) noexcept
{
    for (unsigned int i = 0; i < 4; ++i)
        out[offset + i] = static_cast<std::uint8_t>((value >> (i * 8u)) & 0xffu);
}

inline std::uint32_t readU32(const EncodedChain& in, std::size_t offset) noexcept
{
    std::uint32_t value = 0;
    for (unsigned int i = 0; i < 4; ++i)
        value |= static_cast<std::uint32_t>(in[offset + i]) << (i * 8u);
    return value;
}

inline std::uint32_t checksum(const EncodedChain& data) noexcept
{
    // FNV-1a over the payload, excluding the trailing checksum field.
    std::uint32_t hash = 2166136261u;
    for (std::size_t i = 0; i < encodedSize - 4; ++i)
    {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}
} // namespace detail

// Stable, explicitly little-endian representation. No compiler padding,
// pointers, JUCE objects, or platform-dependent struct layout are persisted.
inline bool encode(const PedalInstanceChain& chain, EncodedChain& output) noexcept
{
    if (!isValid(chain))
        return false;

    output.fill(0);
    output[0] = 'G';
    output[1] = 'B';
    output[2] = 'P';
    output[3] = 'I';
    output[4] = formatVersion;
    output[5] = static_cast<std::uint8_t>(chain.count);
    detail::writeU32(output, 6, chain.nextInstanceId);

    constexpr std::size_t recordStart = 10;
    constexpr std::size_t recordSize = 10;
    for (std::size_t i = 0; i < chain.count; ++i)
    {
        const auto offset = recordStart + i * recordSize;
        const auto& pedal = chain.slots[i];
        detail::writeU32(output, offset, pedal.instanceId);
        output[offset + 4] = pedal.effectType;
        detail::writeU32(output, offset + 5, std::bit_cast<std::uint32_t>(pedal.mixPercent));
        output[offset + 9] = pedal.enabled ? 1u : 0u;
    }

    detail::writeU32(output, encodedSize - 4, detail::checksum(output));
    return true;
}

inline bool decode(const EncodedChain& input, PedalInstanceChain& output) noexcept
{
    if (input[0] != 'G' || input[1] != 'B' || input[2] != 'P'
        || input[3] != 'I' || input[4] != formatVersion
        || input[5] > maximumPedals
        || detail::readU32(input, encodedSize - 4) != detail::checksum(input))
        return false;

    PedalInstanceChain candidate {};
    candidate.count = input[5];
    candidate.nextInstanceId = detail::readU32(input, 6);

    constexpr std::size_t recordStart = 10;
    constexpr std::size_t recordSize = 10;
    for (std::size_t i = 0; i < candidate.count; ++i)
    {
        const auto offset = recordStart + i * recordSize;
        if (input[offset + 9] > 1u)
            return false;

        candidate.slots[i] = {
            detail::readU32(input, offset),
            input[offset + 4],
            std::bit_cast<float>(detail::readU32(input, offset + 5)),
            input[offset + 9] != 0u
        };
    }

    // Reject non-zero data in unused records rather than silently accepting
    // malformed or partially overwritten state.
    for (std::size_t i = candidate.count; i < maximumPedals; ++i)
    {
        const auto offset = recordStart + i * recordSize;
        for (std::size_t byte = 0; byte < recordSize; ++byte)
            if (input[offset + byte] != 0u)
                return false;
    }

    if (!isValid(candidate))
        return false;

    output = candidate;
    return true;
}

// One-way migration from the legacy type-mask + unique-order representation.
// Legacy order contains ten unique effect types; only active types are copied.
inline bool migrateLegacy(const std::array<int, maximumPedals>& order,
                          std::uint32_t activeMask,
                          const std::array<float, maximumPedals>& mixes,
                          std::uint16_t enabledMask,
                          PedalInstanceChain& output) noexcept
{
    PedalInstanceChain candidate {};
    std::uint16_t seenEffects = 0;
    if ((activeMask & ~((1u << maximumEffectType) - 1u)) != 0u)
        return false;

    for (std::size_t slot = 0; slot < order.size(); ++slot)
    {
        const int effect = order[slot];
        if (effect < 0 || effect >= maximumEffectType)
            return false;
        const auto effectBit = static_cast<std::uint16_t>(1u << effect);
        if ((seenEffects & effectBit) != 0u)
            return false;
        seenEffects = static_cast<std::uint16_t>(seenEffects | effectBit);
        if ((activeMask & effectBit) == 0u)
            continue;
        if (!std::isfinite(mixes[slot]) || mixes[slot] < 0.0f || mixes[slot] > 100.0f)
            return false;

        std::uint32_t id = 0;
        if (!append(candidate, effect, &id))
            return false;
        auto& pedal = candidate.slots[candidate.count - 1];
        pedal.mixPercent = mixes[slot];
        pedal.enabled = (enabledMask & static_cast<std::uint16_t>(1u << slot)) != 0u;
    }

    if (!isValid(candidate))
        return false;
    output = candidate;
    return true;
}
} // namespace gbdv::instances::state
