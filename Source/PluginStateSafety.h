#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace gbdv::state
{
inline constexpr std::uint64_t defaultPedalOrderCode = 0x9876542310ULL;
inline constexpr std::array<int, 10> defaultPedalOrder { 0, 1, 3, 2, 4, 5, 6, 7, 8, 9 };

inline constexpr bool isValidPedalOrderCode(std::uint64_t code) noexcept
{
    if ((code >> 40u) != 0u) return false;
    std::uint16_t seen = 0;
    for (unsigned int slot = 0; slot < 10u; ++slot)
    {
        const auto effect = static_cast<unsigned int>((code >> (slot * 4u)) & 0x0fu);
        if (effect >= 13u) return false;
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

inline constexpr std::array<int, 10> decodePedalOrder(std::uint64_t code) noexcept
{
    const auto safeCode = normalisePedalOrderCode(code);
    std::array<int, 10> order {};
    for (std::size_t slot = 0; slot < order.size(); ++slot)
        order[slot] = static_cast<int>((safeCode >> (slot * 4u)) & 0x0fu);
    return order;
}

inline constexpr bool encodePedalOrder(const std::array<int, 10>& order,
                                       std::uint64_t& code) noexcept
{
    std::uint16_t seen = 0;
    std::uint64_t encoded = 0;
    for (std::size_t slot = 0; slot < order.size(); ++slot)
    {
        if (order[slot] < 0 || order[slot] >= 13) return false;
        const auto effect = static_cast<unsigned int>(order[slot]);
        const auto bit = static_cast<std::uint16_t>(1u << effect);
        if ((seen & bit) != 0u) return false;
        seen = static_cast<std::uint16_t>(seen | bit);
        encoded |= static_cast<std::uint64_t>(effect) << (slot * 4u);
    }
    code = encoded;
    return true;
}
} // namespace gbdv::state
