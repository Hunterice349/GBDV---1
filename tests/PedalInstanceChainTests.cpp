#include "PedalInstanceChain.h"

#include <array>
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

void testTenIdenticalEffectsHaveIndependentIdentities()
{
    gbdv::instances::PedalInstanceChain chain;
    std::array<std::uint32_t, 10> ids {};

    for (auto& id : ids)
        require(gbdv::instances::append(chain, 1, &id),
                "Ten Fuzz instances must be accepted");

    require(chain.count == 10, "The chain must contain ten instances");
    require(gbdv::instances::isValid(chain), "Ten duplicate types must form a valid chain");

    for (std::size_t i = 0; i < ids.size(); ++i)
    {
        require(ids[i] != 0, "Every instance must have a non-zero identity");
        require(gbdv::instances::findSlot(chain, ids[i]) == static_cast<int>(i),
                "Each instance ID must resolve to its own slot");
        require(chain.slots[i].effectType == 1, "All ten slots must retain the Fuzz type");
        for (std::size_t j = i + 1; j < ids.size(); ++j)
            require(ids[i] != ids[j], "Repeated effect types must still have unique instance IDs");
    }

    require(!gbdv::instances::append(chain, 1), "An eleventh pedal must be rejected safely");
    require(!gbdv::instances::append(chain, -1), "Invalid effect types must be rejected");
    require(!gbdv::instances::append(chain, 13), "Out-of-range effect types must be rejected");
}

void testSettingsAreStoredPerInstance()
{
    gbdv::instances::PedalInstanceChain chain;
    std::uint32_t first = 0, second = 0;
    require(gbdv::instances::append(chain, 1, &first), "First Fuzz must append");
    require(gbdv::instances::append(chain, 1, &second), "Second Fuzz must append");

    require(gbdv::instances::setMix(chain, first, 25.0f), "First MIX must update");
    require(gbdv::instances::setMix(chain, second, 80.0f), "Second MIX must update");
    require(gbdv::instances::setEnabled(chain, first, false), "First bypass must update");

    require(chain.slots[0].mixPercent == 25.0f, "First instance must retain its own MIX");
    require(chain.slots[1].mixPercent == 80.0f, "Second instance must retain its own MIX");
    require(!chain.slots[0].enabled && chain.slots[1].enabled,
            "Bypass state must be independent per instance");
    require(!gbdv::instances::setMix(chain, first, std::numeric_limits<float>::quiet_NaN()),
            "NaN MIX must be rejected");
    require(gbdv::instances::setMix(chain, first, 150.0f),
            "Finite out-of-range MIX must be safely clamped");
    require(chain.slots[0].mixPercent == 100.0f, "MIX must clamp to 100 percent");
}

void testReorderAndRemovalPreserveIdentityAndSettings()
{
    gbdv::instances::PedalInstanceChain chain;
    std::uint32_t fuzzA = 0, chorus = 0, fuzzB = 0;
    require(gbdv::instances::append(chain, 1, &fuzzA), "Fuzz A append");
    require(gbdv::instances::append(chain, 2, &chorus), "Chorus append");
    require(gbdv::instances::append(chain, 1, &fuzzB), "Fuzz B append");
    require(gbdv::instances::setMix(chain, fuzzB, 17.0f), "Fuzz B MIX update");
    require(gbdv::instances::setEnabled(chain, fuzzB, false), "Fuzz B bypass update");

    require(gbdv::instances::move(chain, 2, 0), "Moving a slot must succeed");
    require(chain.slots[0].instanceId == fuzzB, "Moved pedal identity must be preserved");
    require(chain.slots[0].mixPercent == 17.0f && !chain.slots[0].enabled,
            "MIX and bypass must move with the pedal instance");
    require(chain.slots[1].instanceId == fuzzA && chain.slots[2].instanceId == chorus,
            "Other pedals must retain their relative order");

    require(gbdv::instances::remove(chain, fuzzA), "An exact instance must be removable");
    require(chain.count == 2, "Removing one duplicate must remove only one instance");
    require(gbdv::instances::findSlot(chain, fuzzB) == 0,
            "The other Fuzz must remain installed");
    require(gbdv::instances::findSlot(chain, chorus) == 1,
            "Chorus must remain installed");
    require(!gbdv::instances::remove(chain, fuzzA), "Removing an absent instance must fail safely");
    require(gbdv::instances::isValid(chain), "Chain must remain valid after edits");
}

void testValidationRejectsCorruptState()
{
    gbdv::instances::PedalInstanceChain chain;
    std::uint32_t id = 0;
    require(gbdv::instances::append(chain, 4, &id), "Chorus append");
    chain.slots[0].instanceId = 0;
    require(!gbdv::instances::isValid(chain), "Zero IDs must be rejected");
    chain.slots[0].instanceId = id;
    chain.slots[0].mixPercent = 101.0f;
    require(!gbdv::instances::isValid(chain), "Out-of-range MIX must be rejected");
    chain.slots[0].mixPercent = 50.0f;
    chain.slots[0].effectType = 13;
    require(!gbdv::instances::isValid(chain), "Invalid effect types must be rejected");
}
}

int main()
{
    testTenIdenticalEffectsHaveIndependentIdentities();
    testSettingsAreStoredPerInstance();
    testReorderAndRemovalPreserveIdentityAndSettings();
    testValidationRejectsCorruptState();
    std::cout << "All pedal instance chain tests passed.\n";
    return EXIT_SUCCESS;
}
