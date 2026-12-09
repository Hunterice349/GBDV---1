#include "EffectOrder.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testMoveToEarlierAndLaterSlots()
{
    {
        std::array<int, 3> order { 0, 1, 2 };
        require(ufx::moveEffectInOrder(order, 0, 2), "Move first effect to last slot");
        require((order == std::array<int, 3> { 1, 2, 0 }), "First-to-last order");
    }
    {
        std::array<int, 3> order { 0, 1, 2 };
        require(ufx::moveEffectInOrder(order, 2, 0), "Move last effect to first slot");
        require((order == std::array<int, 3> { 2, 0, 1 }), "Last-to-first order");
    }
    {
        std::array<int, 3> order { 2, 0, 1 };
        require(ufx::moveEffectInOrder(order, 0, 1), "Move middle effect one slot right");
        require((order == std::array<int, 3> { 2, 1, 0 }), "Middle-to-right order");
    }
}

void testEveryPermutationPreservesAllEffects()
{
    constexpr std::array<std::array<int, 3>, 6> permutations {{
        {{ 0, 1, 2 }}, {{ 0, 2, 1 }}, {{ 1, 0, 2 }},
        {{ 1, 2, 0 }}, {{ 2, 0, 1 }}, {{ 2, 1, 0 }}
    }};

    for (const auto& initial : permutations)
        for (const int source : { 0, 1, 2 })
            for (const int target : { 0, 1, 2 })
            {
                auto order = initial;
                const bool changed = ufx::moveEffectInOrder(order, source, target);
                if (source == target)
                {
                    require(!changed, "Dropping onto the same effect must be a no-op");
                    require(order == initial, "Same-effect drop must preserve order");
                    continue;
                }

                require(changed, "Valid distinct source and target must reorder");
                auto sorted = order;
                std::sort(sorted.begin(), sorted.end());
                require((sorted == std::array<int, 3> { 0, 1, 2 }),
                        "Reorder must preserve each effect exactly once");
                const auto sourceIt = std::find(order.begin(), order.end(), source);
                const auto targetIt = std::find(initial.begin(), initial.end(), target);
                require(sourceIt - order.begin() == targetIt - initial.begin(),
                        "Moved effect must occupy target's former slot");
            }
}

void testInvalidInputsDoNotMutateOrder()
{
    const std::array<int, 3> original { 0, 1, 2 };
    for (const auto pair : { std::array<int, 2> { -1, 1 },
                             std::array<int, 2> { 3, 1 },
                             std::array<int, 2> { 1, -1 },
                             std::array<int, 2> { 1, 3 },
                             std::array<int, 2> { 1, 1 } })
    {
        auto order = original;
        require(!ufx::moveEffectInOrder(order, pair[0], pair[1]),
                "Invalid effect index or identical target must be rejected");
        require(order == original, "Rejected move must not mutate order");
    }

    auto malformed = std::array<int, 3> { 0, 0, 2 };
    const auto before = malformed;
    require(!ufx::moveEffectInOrder(malformed, 0, 2),
            "Malformed persisted order must be rejected");
    require(malformed == before, "Malformed order must remain untouched");
}
}

int main()
{
    testMoveToEarlierAndLaterSlots();
    testEveryPermutationPreservesAllEffects();
    testInvalidInputsDoNotMutateOrder();
    std::cout << "All Effect Order tests passed.\n";
    return EXIT_SUCCESS;
}
