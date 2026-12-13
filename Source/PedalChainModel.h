#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace gbdv::chain
{
inline constexpr std::size_t maximumPedals = 12;
inline constexpr int effectTypeCount = 13;

struct PedalInstance
{
    std::uint32_t instanceId = 0;
    std::uint8_t effectType = 0;
    float mixPercent = 100.0f;
    bool enabled = true;
};

struct PedalChain
{
    std::array<PedalInstance, maximumPedals> pedals {};
    std::size_t count = 0;
    std::uint32_t nextInstanceId = 1;
};

inline bool containsInstance(const PedalChain& chain, std::uint32_t instanceId) noexcept
{
    if (instanceId == 0 || chain.count > maximumPedals)
        return false;
    for (std::size_t i = 0; i < chain.count; ++i)
        if (chain.pedals[i].instanceId == instanceId)
            return true;
    return false;
}

inline bool isValid(const PedalChain& chain) noexcept
{
    if (chain.count > maximumPedals || chain.nextInstanceId == 0)
        return false;

    for (std::size_t i = 0; i < chain.count; ++i)
    {
        const auto& pedal = chain.pedals[i];
        if (pedal.instanceId == 0
            || pedal.effectType >= effectTypeCount
            || !std::isfinite(pedal.mixPercent)
            || pedal.mixPercent < 0.0f
            || pedal.mixPercent > 100.0f)
            return false;

        for (std::size_t j = i + 1; j < chain.count; ++j)
            if (pedal.instanceId == chain.pedals[j].instanceId)
                return false;
    }
    return true;
}

inline bool append(PedalChain& chain, int effectType, std::uint32_t* createdId = nullptr) noexcept
{
    if (chain.count >= maximumPedals || effectType < 0 || effectType >= effectTypeCount
        || chain.nextInstanceId == 0)
        return false;

    // IDs identify physical instances, not effect models. Repeated models are valid.
    auto candidate = chain.nextInstanceId;
    for ( std::size_t attempts = 0; attempts <= maximumPedals; ++attempts)
    {
        if (candidate == 0)
            candidate = 1;
        if (!containsInstance(chain, candidate))
            break;
        ++candidate;
    }
    if (containsInstance(chain, candidate))
        return false;

    auto& pedal = chain.pedals[chain.count++];
    pedal.instanceId = candidate;
    pedal.effectType = static_cast<std::uint8_t>(effectType);
    pedal.mixPercent = 100.0f;
    pedal.enabled = true;

    chain.nextInstanceId = candidate + 1;
    if (chain.nextInstanceId == 0)
        chain.nextInstanceId = 1;
    if (createdId != nullptr)
        *createdId = candidate;
    return true;
}

inline bool removeAt(PedalChain& chain, std::size_t index) noexcept
{
    if (chain.count > maximumPedals || index >= chain.count)
        return false;

    for (std::size_t i = index; i + 1 < chain.count; ++i)
        chain.pedals[i] = chain.pedals[i + 1];
    --chain.count;
    chain.pedals[chain.count] = {};
    return true;
}

inline bool removeInstance(PedalChain& chain, std::uint32_t instanceId) noexcept
{
    if (chain.count > maximumPedals || instanceId == 0)
        return false;
    for (std::size_t i = 0; i < chain.count; ++i)
        if (chain.pedals[i].instanceId == instanceId)
            return removeAt(chain, i);
    return false;
}

inline bool move(PedalChain& chain, std::size_t from, std::size_t to) noexcept
{
    if (chain.count > maximumPedals || from >= chain.count || to >= chain.count)
        return false;
    if (from == to)
        return true;

    const auto moving = chain.pedals[from];
    if (from < to)
        for (std::size_t i = from; i < to; ++i)
            chain.pedals[i] = chain.pedals[i + 1];
    else
        for (std::size_t i = from; i > to; --i)
            chain.pedals[i] = chain.pedals[i - 1];
    chain.pedals[to] = moving;
    return true;
}

inline bool setMix(PedalChain& chain, std::uint32_t instanceId, float mixPercent) noexcept
{
    if (chain.count > maximumPedals || instanceId == 0 || !std::isfinite(mixPercent))
        return false;
    for (std::size_t i = 0; i < chain.count; ++i)
    {
        auto& pedal = chain.pedals[i];
        if (pedal.instanceId == instanceId)
        {
            pedal.mixPercent = mixPercent < 0.0f ? 0.0f
                : (mixPercent > 100.0f ? 100.0f : mixPercent);
            return true;
        }
    }
    return false;
}

inline bool setEnabled(PedalChain& chain, std::uint32_t instanceId, bool enabled) noexcept
{
    if (chain.count > maximumPedals || instanceId == 0)
        return false;
    for (std::size_t i = 0; i < chain.count; ++i)
        if (chain.pedals[i].instanceId == instanceId)
        {
            chain.pedals[i].enabled = enabled;
            return true;
        }
    return false;
}
} // namespace gbdv::chain
