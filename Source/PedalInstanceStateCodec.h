#pragma once

#include "PedalInstanceState.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace gbdv::instance
{
// Portable, bounded little-endian codec for the versioned per-pedal state.
// This is deliberately independent of JUCE so malformed-state handling can
// be tested without constructing an AudioProcessor.
namespace codec_detail
{
inline constexpr std::uint8_t magic[4] { 'G', 'B', 'P', 'S' };

inline bool writeU8(std::uint8_t value, std::uint8_t* output,
                    std::size_t capacity, std::size_t& position) noexcept
{
    if (output == nullptr || position >= capacity) return false;
    output[position++] = value;
    return true;
}

inline bool writeU32(std::uint32_t value, std::uint8_t* output,
                     std::size_t capacity, std::size_t& position) noexcept
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        if (!writeU8(static_cast<std::uint8_t>((value >> shift) & 0xffu),
                     output, capacity, position))
            return false;
    return true;
}

inline bool readU8(const std::uint8_t* input, std::size_t size,
                   std::size_t& position, std::uint8_t& value) noexcept
{
    if (input == nullptr || position >= size) return false;
    value = input[position++];
    return true;
}

inline bool readU32(const std::uint8_t* input, std::size_t size,
                    std::size_t& position, std::uint32_t& value) noexcept
{
    value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
    {
        std::uint8_t byte = 0;
        if (!readU8(input, size, position, byte)) return false;
        value |= static_cast<std::uint32_t>(byte) << shift;
    }
    return true;
}

inline std::uint32_t floatBits(float value) noexcept
{
    std::uint32_t bits = 0;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

inline float bitsFloat(std::uint32_t bits) noexcept
{
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}
} // namespace codec_detail

inline std::size_t encodedSize(const ProjectState& state) noexcept
{
    if (!isValid(state)) return 0;

    // Header: magic + version + pedal count + next instance ID.
    std::size_t size = 16;
    for (std::size_t i = 0; i < state.count; ++i)
    {
        const auto modelId = getModelId(state.pedals[i]);
        size += 4u + 1u + modelId.size() + 1u + 4u + 1u
            + static_cast<std::size_t>(state.pedals[i].parameterCount) * 8u;
    }
    return size;
}

inline bool encodeState(const ProjectState& state, std::uint8_t* destination,
                        std::size_t capacity, std::size_t& bytesWritten) noexcept
{
    bytesWritten = 0;
    const auto required = encodedSize(state);
    if (required == 0 || destination == nullptr || capacity < required)
        return false;

    std::size_t position = 0;
    for (const auto byte : codec_detail::magic)
        if (!codec_detail::writeU8(byte, destination, capacity, position)) return false;

    if (!codec_detail::writeU32(state.version, destination, capacity, position)
        || !codec_detail::writeU32(static_cast<std::uint32_t>(state.count),
                                   destination, capacity, position)
        || !codec_detail::writeU32(state.nextInstanceId, destination, capacity, position))
        return false;

    for (std::size_t i = 0; i < state.count; ++i)
    {
        const auto& pedal = state.pedals[i];
        const auto modelId = getModelId(pedal);
        if (!codec_detail::writeU32(pedal.instanceId, destination, capacity, position)
            || !codec_detail::writeU8(static_cast<std::uint8_t>(modelId.size()),
                                      destination, capacity, position))
            return false;

        for (const char character : modelId)
            if (!codec_detail::writeU8(static_cast<std::uint8_t>(character),
                                       destination, capacity, position))
                return false;

        if (!codec_detail::writeU8(pedal.parameterCount, destination, capacity, position)
            || !codec_detail::writeU32(codec_detail::floatBits(pedal.mixPercent),
                                       destination, capacity, position)
            || !codec_detail::writeU8(pedal.enabled ? 1u : 0u,
                                      destination, capacity, position))
            return false;

        for (std::size_t p = 0; p < pedal.parameterCount; ++p)
            if (!codec_detail::writeU32(pedal.parameters[p].key, destination, capacity, position)
                || !codec_detail::writeU32(codec_detail::floatBits(pedal.parameters[p].value),
                                           destination, capacity, position))
                return false;
    }

    bytesWritten = position;
    return position == required;
}

inline bool decodeState(const std::uint8_t* source, std::size_t size,
                        ProjectState& destination) noexcept
{
    destination = {};
    if (source == nullptr || size < 16) return false;

    std::size_t position = 0;
    for (const auto expected : codec_detail::magic)
    {
        std::uint8_t actual = 0;
        if (!codec_detail::readU8(source, size, position, actual) || actual != expected)
            return false;
    }

    std::uint32_t version = 0, count = 0, nextInstanceId = 0;
    if (!codec_detail::readU32(source, size, position, version)
        || !codec_detail::readU32(source, size, position, count)
        || !codec_detail::readU32(source, size, position, nextInstanceId)
        || version != stateVersion || count > maximumPedals || nextInstanceId == 0)
        return false;

    ProjectState decoded;
    decoded.version = version;
    decoded.count = count;
    decoded.nextInstanceId = nextInstanceId;

    for (std::size_t i = 0; i < decoded.count; ++i)
    {
        auto& pedal = decoded.pedals[i];
        std::uint8_t modelLength = 0, parameterCount = 0, enabled = 0;
        std::uint32_t mixBits = 0;

        if (!codec_detail::readU32(source, size, position, pedal.instanceId)
            || !codec_detail::readU8(source, size, position, modelLength)
            || modelLength == 0 || modelLength >= maximumModelIdLength
            || position > size || static_cast<std::size_t>(modelLength) > size - position)
            return false;

        for (std::size_t c = 0; c < modelLength; ++c)
        {
            std::uint8_t character = 0;
            if (!codec_detail::readU8(source, size, position, character) || character == 0)
                return false;
            pedal.modelId[c] = static_cast<char>(character);
        }

        if (!codec_detail::readU8(source, size, position, parameterCount)
            || parameterCount > maximumParametersPerPedal
            || !codec_detail::readU32(source, size, position, mixBits)
            || !codec_detail::readU8(source, size, position, enabled)
            || enabled > 1)
            return false;

        pedal.parameterCount = parameterCount;
        pedal.mixPercent = codec_detail::bitsFloat(mixBits);
        pedal.enabled = enabled != 0;

        for (std::size_t p = 0; p < pedal.parameterCount; ++p)
        {
            std::uint32_t valueBits = 0;
            if (!codec_detail::readU32(source, size, position, pedal.parameters[p].key)
                || !codec_detail::readU32(source, size, position, valueBits))
                return false;
            pedal.parameters[p].value = codec_detail::bitsFloat(valueBits);
        }
    }

    if (position != size || !isValid(decoded))
        return false;

    destination = decoded;
    return true;
}
} // namespace gbdv::instance
