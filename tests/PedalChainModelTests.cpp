#include "PedalChainModel.h"

#include <cstdlib>
#include <iostream>
#include <limits>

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

void testDuplicateModelsHaveIndependentIdentities()
{
    gbdv::chain::PedalChain chain;
    std::uint32_t first = 0, second = 0;
    require(gbdv::chain::append(chain, 0, &first), "First Drive instance must append");
    require(gbdv::chain::append(chain, 0, &second), "Second Drive instance must append");
    require(first != second, "Repeated models must receive unique instance IDs");
    require(chain.count == 2 && chain.pedals[0].effectType == chain.pedals[1].effectType,
            "Repeated effect models must coexist in the chain");
    require(gbdv::chain::setMix(chain, first, 25.0f), "First instance MIX must be editable");
    require(gbdv::chain::setMix(chain, second, 75.0f), "Second instance MIX must be editable");
    require(chain.pedals[0].mixPercent == 25.0f && chain.pedals[1].mixPercent == 75.0f,
            "Each repeated model must retain its own MIX");
    require(gbdv::chain::isValid(chain), "Chain with repeated effect models must be valid");
}

void testReorderAndRemovePreserveIdentity()
{
    gbdv::chain::PedalChain chain;
    std::uint32_t driveA = 0, fuzz = 0, driveB = 0;
    require(gbdv::chain::append(chain, 0, &driveA), "Drive A append");
    require(gbdv::chain::append(chain, 1, &fuzz), "Fuzz append");
    require(gbdv::chain::append(chain, 0, &driveB), "Drive B append");
    gbdv::chain::setMix(chain, driveA, 12.0f);
    gbdv::chain::setMix(chain, driveB, 88.0f);
    gbdv::chain::setEnabled(chain, driveB, false);

    require(gbdv::chain::move(chain, 2, 0), "Moving an instance must succeed");
    require(chain.pedals[0].instanceId == driveB && chain.pedals[0].mixPercent == 88.0f
            && !chain.pedals[0].enabled,
            "Reordering must move the full instance state");
    require(gbdv::chain::removeInstance(chain, driveB), "Removing a selected duplicate must succeed");
    require(chain.count == 2 && chain.pedals[0].instanceId == driveA,
            "Removing one duplicate must leave the other duplicate installed");
    require(gbdv::chain::containsInstance(chain, fuzz), "Unrelated pedal must remain installed");
    require(!gbdv::chain::containsInstance(chain, driveB), "Removed instance ID must be absent");
    require(gbdv::chain::isValid(chain), "Reordered and reduced chain must remain valid");
}

void testCapacityAndInputValidation()
{
    gbdv::chain::PedalChain chain;
    for (std::size_t i = 0; i < gbdv::chain::maximumPedals; ++i)
        require(gbdv::chain::append(chain, static_cast<int>(i % gbdv::chain::effectTypeCount)),
                "All twelve slots must be appendable");
    require(!gbdv::chain::append(chain, 0), "Thirteenth pedal must be rejected");
    require(!gbdv::chain::append(chain, -1), "Negative effect type must be rejected");
    require(!gbdv::chain::append(chain, gbdv::chain::effectTypeCount),
            "Out-of-range effect type must be rejected");
    require(gbdv::chain::isValid(chain), "Full twelve-pedal chain must be valid");
    require(!gbdv::chain::setMix(chain, chain.pedals[0].instanceId,
                std::numeric_limits<float>::quiet_NaN()),
            "NaN MIX must be rejected");
    require(gbdv::chain::setMix(chain, chain.pedals[0].instanceId, 150.0f),
            "Finite out-of-range MIX must be safely clamped");
    require(chain.pedals[0].mixPercent == 100.0f, "MIX must clamp to 100 percent");
}
}

int main()
{
    testDuplicateModelsHaveIndependentIdentities();
    testReorderAndRemovePreserveIdentity();
    testCapacityAndInputValidation();
    std::cout << "All pedal chain model tests passed.\n";
    return EXIT_SUCCESS;
}
