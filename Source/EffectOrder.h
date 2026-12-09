#pragma once

#include <algorithm>
#include <array>

namespace ufx
{
// Reorders the three currently implemented effects by moving sourceEffect
// into the slot occupied by targetEffect. Kept independent of JUCE so its
// behaviour can be exhaustively unit-tested.
inline bool moveEffectInOrder(std::array<int, 3>& order,
                              int sourceEffect,
                              int targetEffect) noexcept
{
    if (sourceEffect < 0 || sourceEffect > 2
        || targetEffect < 0 || targetEffect > 2
        || sourceEffect == targetEffect)
        return false;

    // Refuse malformed state rather than mutating it during a UI drag.
    if (order[0] < 0 || order[0] > 2
        || order[1] < 0 || order[1] > 2
        || order[2] < 0 || order[2] > 2
        || order[0] == order[1]
        || order[0] == order[2]
        || order[1] == order[2])
        return false;

    const auto fromIt = std::find(order.begin(), order.end(), sourceEffect);
    const auto toIt = std::find(order.begin(), order.end(), targetEffect);
    if (fromIt == order.end() || toIt == order.end())
        return false;

    const auto from = static_cast<int>(fromIt - order.begin());
    const auto to = static_cast<int>(toIt - order.begin());
    if (from < to)
        std::rotate(order.begin() + from, order.begin() + from + 1, order.begin() + to + 1);
    else
        std::rotate(order.begin() + to, order.begin() + from, order.begin() + from + 1);
    return true;
}
} // namespace ufx
