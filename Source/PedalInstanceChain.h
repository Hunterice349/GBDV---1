#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace gbdv::instances
{
inline constexpr std::size_t maximumPedals = 10;
inline constexpr int maximumEffectType = 13;
inline constexpr std::uint32_t invalidInstanceId = 0;

struct PedalInstance
{
    std::uint32_t instanceId = invalidInstanceId;
    std::uint8_t effectType = 0;
    float mixPercent = 100.0f;
    bool enabled = true;
};

struct PedalInstanceChain
{
    std::array<PedalInstance, maximumPedals> slots {};
    std::size_t count = 0;
    std::uint32_t nextInstanceId = 1;
};

inline bool isValidEffectType(int effectType) noexcept
{
    return effectType >= 0 && effectType < maximumEffectType;
}

inline bool containsInstanceId(const PedalInstanceChain& chain,
                               std::uint32_t instanceId) noexcept
{
    if (instanceId == invalidInstanceId)
        return false;
    for (std::size_t i = 0; i < chain.count && i < maximumPedals; ++i)
        if (chain.slots[i].instanceId == instanceId)
            return true;
    return false;
}

inline int findSlot(const PedalInstanceChain& chain,
                    std::uint32_t instanceId) noexcept
{
    if (instanceId == invalidInstanceId)
        return -1;
    for (std::size_t i = 0; i < chain.count && i < maximumPedals; ++i)
        if (chain.slots[i].instanceId == instanceId)
            return static_cast<int>(i);
    return -1;
}

inline bool isValid(const PedalInstanceChain& chain) noexcept
{
    if (chain.count > maximumPedals || chain.nextInstanceId == invalidInstanceId)
        return false;

    for (std::size_t i = 0; i < chain.count; ++i)
    {
        const auto& instance = chain.slots[i];
        if (instance.instanceId == invalidInstanceId
            || !isValidEffectType(static_cast<int>(instance.effectType))
            || !std::isfinite(instance.mixPercent)
            || instance.mixPercent < 0.0f || instance.mixPercent > 100.0f)
            return false;

        for (std::size_t j = i + 1; j < chain.count; ++j)
            if (chain.slots[j].instanceId == instance.instanceId)
                return false;
    }
    return true;
}

inline std::uint32_t allocateInstanceId(PedalInstanceChain& chain) noexcept
{
    // Zero is reserved as an invalid ID. Wrap safely and never reuse an ID
    // that is still present in the active chain.
    for (std::size_t attempt = 0; attempt <= maximumPedals; ++attempt)
    {
        auto candidate = chain.nextInstanceId++;
        if (chain.nextInstanceId == invalidInstanceId)
            chain.nextInstanceId = 1;
        if (candidate != invalidInstanceId && !containsInstanceId(chain, candidate))
            return candidate;
    }
    return invalidInstanceId;
}

inline float defaultMixForEffect(int effectType) noexcept
{
    // Preserve the established wet/dry defaults from the original chain.
    return effectType == 2 || (effectType >= 4 && effectType <= 9)
        ? 35.0f : 100.0f;
}

inline bool append(PedalInstanceChain& chain, int effectType,
                   std::uint32_t* createdInstanceId = nullptr) noexcept
{
    if (!isValidEffectType(effectType) || chain.count >= maximumPedals
        || !isValid(chain))
        return false;

    const auto id = allocateInstanceId(chain);
    if (id == invalidInstanceId)
        return false;

    chain.slots[chain.count++] = {
        id, static_cast<std::uint8_t>(effectType),
        defaultMixForEffect(effectType), true
    };
    if (createdInstanceId != nullptr)
        *createdInstanceId = id;
    return true;
}

inline bool remove(PedalInstanceChain& chain, std::uint32_t instanceId) noexcept
{
    if (!isValid(chain))
        return false;
    const int found = findSlot(chain, instanceId);
    if (found < 0)
        return false;

    const auto slot = static_cast<std::size_t>(found);
    for (std::size_t i = slot; i + 1 < chain.count; ++i)
        chain.slots[i] = chain.slots[i + 1];
    --chain.count;
    chain.slots[chain.count] = {};
    return true;
}

inline bool move(PedalInstanceChain& chain, std::size_t from,
                 std::size_t to) noexcept
{
    if (!isValid(chain) || from >= chain.count || to >= chain.count)
        return false;
    if (from == to)
        return true;

    const auto moving = chain.slots[from];
    if (from < to)
        for (std::size_t i = from; i < to; ++i)
            chain.slots[i] = chain.slots[i + 1];
    else
        for (std::size_t i = from; i > to; --i)
            chain.slots[i] = chain.slots[i - 1];
    chain.slots[to] = moving;
    return true;
}

inline bool setMix(PedalInstanceChain& chain, std::uint32_t instanceId,
                   float mixPercent) noexcept
{
    if (!std::isfinite(mixPercent))
        return false;
    const int slot = findSlot(chain, instanceId);
    if (slot < 0 || !isValid(chain))
        return false;
    chain.slots[static_cast<std::size_t>(slot)].mixPercent =
        std::clamp(mixPercent, 0.0f, 100.0f);
    return true;
}

inline bool setEnabled(PedalInstanceChain& chain, std::uint32_t instanceId,
                       bool enabled) noexcept
{
    const int slot = findSlot(chain, instanceId);
    if (slot < 0 || !isValid(chain))
        return false;
    chain.slots[static_cast<std::size_t>(slot)].enabled = enabled;
    return true;
}

} // namespace gbdv::instances
