#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace gbdv::state
{
inline constexpr std::uint64_t defaultPedalOrderCode = 0x9876542310ULL;
inline constexpr std::array<int, 10> defaultPedalOrder { 0, 1, 3, 2, 4, 5, 6, 7, 8, 9 };

inline constexpr bool isValidPedalOrderCodeAllowDuplicates(std::uint64_t code) noexcept
{
    if ((code >> 40u) != 0u) return false;
    for (unsigned int slot = 0; slot < 10u; ++slot)
        if (((code >> (slot * 4u)) & 0x0fu) >= 14u) return false;
    return true;
}

// The running processor still uses one DSP object per effect type. Keep its
// legacy decoder strict until per-slot DSP instances are installed.
inline constexpr bool isValidPedalOrderCode(std::uint64_t code) noexcept
{
    if (!isValidPedalOrderCodeAllowDuplicates(code)) return false;
    std::uint16_t seen = 0;
    for (unsigned int slot = 0; slot < 10u; ++slot)
    {
        const auto effect = static_cast<unsigned int>((code >> (slot * 4u)) & 0x0fu);
        const auto bit = static_cast<std::uint16_t>(1u << effect);
        if ((seen & bit) != 0u) return false;
        seen = static_cast<std::uint16_t>(seen | bit);
    }
    return true;
}

inline constexpr std::uint64_t normalisePedalOrderCode(std::uint64_t code) noexcept
{
    return isValidPedalOrderCode(code) ? code : defaultPedalOrderCode;
}

inline constexpr std::array<int, 10> decodePedalOrderAllowDuplicates(std::uint64_t code) noexcept
{
    if (!isValidPedalOrderCodeAllowDuplicates(code)) return defaultPedalOrder;
    std::array<int, 10> order {};
    for (std::size_t slot = 0; slot < order.size(); ++slot)
        order[slot] = static_cast<int>((code >> (slot * 4u)) & 0x0fu);
    return order;
}

inline constexpr std::array<int, 10> decodePedalOrder(std::uint64_t code) noexcept
{
    return decodePedalOrderAllowDuplicates(normalisePedalOrderCode(code));
}

inline constexpr bool encodePedalOrder(const std::array<int, 10>& order,
                                       std::uint64_t& code) noexcept
{
    std::uint64_t encoded = 0;
    for (std::size_t slot = 0; slot < order.size(); ++slot)
    {
        if (order[slot] < 0 || order[slot] >= 14) return false;
        encoded |= static_cast<std::uint64_t>(order[slot]) << (slot * 4u);
    }
    code = encoded;
    return true;
}


inline constexpr float defaultEffectMixPercent(int effectIndex) noexcept
{
    return effectIndex == 2 || (effectIndex >= 4 && effectIndex <= 9) ? 35.0f : 100.0f;
}

inline constexpr float combineWetMixPercent(float slotMix, float effectMix) noexcept
{
    slotMix = slotMix >= 0.0f ? slotMix : 0.0f;
    effectMix = effectMix >= 0.0f ? effectMix : 0.0f;
    if (slotMix > 100.0f) slotMix = 100.0f;
    if (effectMix > 100.0f) effectMix = 100.0f;
    return slotMix * effectMix * 0.01f;
}

struct PedalChainLayout
{
    std::array<int, 10> order {};
    std::array<float, 10> mixValues {};
    std::uint32_t activeMask = 0; // legacy effect-type mask
    std::uint16_t activeSlotMask = 0; // actual occupied pedal instances
    std::uint16_t enabledMask = 0x03ffu;
    std::size_t activeCount = 0;
};

// Rebuilds the chain with every installed effect in a contiguous slot range.
// MIX and bypass state travel with the effect when old projects contain gaps.
inline constexpr PedalChainLayout compactPedalChain(
    const std::array<int, 10>& order, std::uint32_t activeMask,
    const std::array<float, 10>& mixValues, std::uint16_t enabledMask) noexcept
{
    PedalChainLayout result {};
    result.mixValues.fill(100.0f);
    result.enabledMask = 0x03ffu;
    result.activeSlotMask = 0u;

    std::size_t destination = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        for (std::size_t oldSlot = 0; oldSlot < order.size(); ++oldSlot)
        {
            const int effect = order[oldSlot];
            if (effect < 0 || effect >= 14) continue;
            const bool active = (activeMask & (1u << effect)) != 0u;
            if (active != (pass == 0)) continue;

            result.order[destination] = effect;
            result.mixValues[destination] = active ? mixValues[oldSlot] : 100.0f;
            if (active)
            {
                ++result.activeCount;
                result.activeMask |= static_cast<std::uint32_t>(1u << effect);
                result.activeSlotMask |= static_cast<std::uint16_t>(1u << destination);
                const auto bit = static_cast<std::uint16_t>(1u << destination);
                if ((enabledMask & static_cast<std::uint16_t>(1u << oldSlot)) != 0u)
                    result.enabledMask |= bit;
                else
                    result.enabledMask &= static_cast<std::uint16_t>(~bit);
            }
            ++destination;
        }
    }
    return result;
}

inline constexpr PedalChainLayout compactPedalChainBySlots(
    const std::array<int, 10>& order, std::uint16_t activeSlotMask,
    const std::array<float, 10>& mixValues, std::uint16_t enabledMask) noexcept
{
    PedalChainLayout result {};
    result.mixValues.fill(100.0f);
    result.enabledMask = 0x03ffu;
    result.activeSlotMask = 0u;
    result.activeMask = 0u;
    std::size_t destination = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        for (std::size_t oldSlot = 0; oldSlot < order.size(); ++oldSlot)
        {
            const int effect = order[oldSlot];
            if (effect < 0 || effect >= 14) continue;
            const bool active = (activeSlotMask & static_cast<std::uint16_t>(1u << oldSlot)) != 0u;
            if (active != (pass == 0)) continue;
            result.order[destination] = effect;
            result.mixValues[destination] = active ? mixValues[oldSlot] : 100.0f;
            if (active)
            {
                ++result.activeCount;
                result.activeSlotMask |= static_cast<std::uint16_t>(1u << destination);
                result.activeMask |= static_cast<std::uint32_t>(1u << effect);
                const auto bit = static_cast<std::uint16_t>(1u << destination);
                if ((enabledMask & static_cast<std::uint16_t>(1u << oldSlot)) != 0u)
                    result.enabledMask |= bit;
                else
                    result.enabledMask &= static_cast<std::uint16_t>(~bit);
            }
            ++destination;
        }
    }
    return result;
}

inline constexpr bool appendPedal(PedalChainLayout& layout, int effect) noexcept
{
    if (effect < 0 || effect >= 14 || layout.activeCount >= layout.order.size())
        return false;
    const auto slot = layout.activeCount;

    // The order array contains both occupied and free effect identities.
    // If the requested effect already has a reserved inactive position, move
    // that identity into the next free chain slot instead of duplicating it.
    // If it is not represented in the ten-entry order yet, replace the free
    // entry at this slot (the processor currently supports ten unique types).
    for (std::size_t existing = slot; existing < layout.order.size(); ++existing)
    {
        if (layout.order[existing] != effect)
            continue;

        if (existing != slot)
        {
            std::swap(layout.order[slot], layout.order[existing]);
            std::swap(layout.mixValues[slot], layout.mixValues[existing]);
        }
        break;
    }

    layout.order[slot] = effect;
    layout.mixValues[slot] = defaultEffectMixPercent(effect);
    layout.enabledMask |= static_cast<std::uint16_t>(1u << slot);
    layout.activeSlotMask |= static_cast<std::uint16_t>(1u << slot);
    layout.activeMask |= static_cast<std::uint32_t>(1u << effect);
    ++layout.activeCount;
    return true;
}

inline constexpr bool removePedalAtSlot(PedalChainLayout& layout, std::size_t slot) noexcept
{
    if (slot >= layout.activeCount) return false;
    const auto removedEffect = layout.order[slot];
    const auto lastActive = layout.activeCount - 1;
    for (std::size_t i = slot; i < lastActive; ++i)
    {
        layout.order[i] = layout.order[i + 1];
        layout.mixValues[i] = layout.mixValues[i + 1];
        const auto currentBit = static_cast<std::uint16_t>(1u << i);
        const auto nextBit = static_cast<std::uint16_t>(1u << (i + 1));
        if ((layout.enabledMask & nextBit) != 0u) layout.enabledMask |= currentBit;
        else layout.enabledMask &= static_cast<std::uint16_t>(~currentBit);
    }

    layout.order[lastActive] = removedEffect;
    layout.mixValues[lastActive] = 100.0f;
    layout.enabledMask |= static_cast<std::uint16_t>(1u << lastActive);
    layout.activeSlotMask &= static_cast<std::uint16_t>(~(1u << lastActive));
    --layout.activeCount;
    layout.activeMask = 0u;
    for (std::size_t i = 0; i < layout.activeCount; ++i)
        layout.activeMask |= static_cast<std::uint32_t>(1u << layout.order[i]);
    return true;
}

inline constexpr bool removePedal(PedalChainLayout& layout, int effect) noexcept
{
    for (std::size_t slot = 0; slot < layout.activeCount; ++slot)
        if (layout.order[slot] == effect)
            return removePedalAtSlot(layout, slot);
    return false;
}

inline constexpr bool swapPedalSlots(PedalChainLayout& layout,
                                     std::size_t first, std::size_t second) noexcept
{
    if (first >= layout.activeCount || second >= layout.activeCount) return false;
    if (first == second) return true;
    std::swap(layout.order[first], layout.order[second]);
    std::swap(layout.mixValues[first], layout.mixValues[second]);
    const auto firstBit = static_cast<std::uint16_t>(1u << first);
    const auto secondBit = static_cast<std::uint16_t>(1u << second);
    const bool firstEnabled = (layout.enabledMask & firstBit) != 0u;
    const bool secondEnabled = (layout.enabledMask & secondBit) != 0u;
    if (firstEnabled != secondEnabled)
        layout.enabledMask ^= static_cast<std::uint16_t>(firstBit | secondBit);
    return true;
}

} // namespace gbdv::state
