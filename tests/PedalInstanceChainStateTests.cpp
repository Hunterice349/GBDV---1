#include "PedalInstanceChainState.h"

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

void testVersionedRoundTripPreservesAllInstanceFields()
{
    gbdv::instances::PedalInstanceChain source;
    std::uint32_t fuzzA = 0, fuzzB = 0, chorus = 0;
    require(gbdv::instances::append(source, 1, &fuzzA), "First Fuzz append");
    require(gbdv::instances::append(source, 1, &fuzzB), "Second Fuzz append");
    require(gbdv::instances::append(source, 2, &chorus), "Chorus append");
    require(gbdv::instances::setMix(source, fuzzA, 23.5f), "First MIX update");
    require(gbdv::instances::setMix(source, fuzzB, 81.25f), "Second MIX update");
    require(gbdv::instances::setEnabled(source, fuzzB, false), "Second bypass update");
    require(gbdv::instances::move(source, 2, 0), "Reorder before saving");

    gbdv::instances::state::EncodedChain bytes {};
    require(gbdv::instances::state::encode(source, bytes), "Valid chain must encode");

    gbdv::instances::PedalInstanceChain restored;
    require(gbdv::instances::state::decode(bytes, restored), "Encoded chain must decode");
    require(restored.count == source.count, "Restored pedal count must match");
    require(restored.nextInstanceId == source.nextInstanceId, "ID allocator state must persist");

    for (std::size_t i = 0; i < source.count; ++i)
    {
        const auto& a = source.slots[i];
        const auto& b = restored.slots[i];
        require(a.instanceId == b.instanceId, "Instance identity must persist");
        require(a.effectType == b.effectType, "Effect type must persist");
        require(a.mixPercent == b.mixPercent, "Per-instance MIX must persist");
        require(a.enabled == b.enabled, "Per-instance bypass must persist");
    }
}

void testCorruptOrUnsupportedStateIsRejectedWithoutChangingOutput()
{
    gbdv::instances::PedalInstanceChain source;
    require(gbdv::instances::append(source, 1), "Fuzz append");
    gbdv::instances::state::EncodedChain bytes {};
    require(gbdv::instances::state::encode(source, bytes), "Encode source");

    gbdv::instances::PedalInstanceChain output;
    require(gbdv::instances::append(output, 3), "Seed output");
    const auto originalId = output.slots[0].instanceId;

    auto corrupt = bytes;
    corrupt[20] ^= 0x40u;
    require(!gbdv::instances::state::decode(corrupt, output), "Checksum must detect changed payload");
    require(output.count == 1 && output.slots[0].instanceId == originalId,
            "Failed decode must leave destination unchanged");

    corrupt = bytes;
    corrupt[4] = 99u;
    // Recompute checksum so this specifically tests version validation.
    gbdv::instances::state::detail::writeU32(
        corrupt, corrupt.size() - 4,
        gbdv::instances::state::detail::checksum(corrupt));
    require(!gbdv::instances::state::decode(corrupt, output), "Unknown versions must be rejected");

    corrupt = bytes;
    corrupt[5] = 11u;
    require(!gbdv::instances::state::decode(corrupt, output), "More than ten slots must be rejected");
}

void testLegacyMigrationCreatesStableIndependentIds()
{
    const std::array<int, 10> order { 0, 1, 3, 2, 4, 5, 6, 7, 8, 9 };
    const std::array<float, 10> mixes { 100.0f, 27.0f, 100.0f, 64.0f, 35.0f,
                                        35.0f, 35.0f, 35.0f, 35.0f, 35.0f };
    constexpr std::uint32_t active = (1u << 1) | (1u << 2) | (1u << 4);
    constexpr std::uint16_t enabled = static_cast<std::uint16_t>((1u << 1) | (1u << 4));

    gbdv::instances::PedalInstanceChain migrated;
    require(gbdv::instances::state::migrateLegacy(order, active, mixes, enabled, migrated),
            "Valid legacy chain must migrate");
    require(migrated.count == 3, "Only active legacy effects must migrate");
    require(migrated.slots[0].effectType == 1 && migrated.slots[0].mixPercent == 27.0f,
            "Legacy Fuzz MIX must remain attached to its slot");
    require(migrated.slots[1].effectType == 2 && migrated.slots[1].mixPercent == 64.0f,
            "Legacy Chorus MIX must remain attached to its slot");
    require(migrated.slots[2].effectType == 4 && migrated.slots[2].mixPercent == 35.0f,
            "Legacy modulation MIX must remain attached to its slot");
    require(migrated.slots[0].enabled && !migrated.slots[1].enabled && migrated.slots[2].enabled,
            "Legacy slot bypass flags must migrate");
    require(migrated.slots[0].instanceId != migrated.slots[1].instanceId
            && migrated.slots[1].instanceId != migrated.slots[2].instanceId,
            "Migrated pedals must receive unique instance IDs");
}
}

int main()
{
    testVersionedRoundTripPreservesAllInstanceFields();
    testCorruptOrUnsupportedStateIsRejectedWithoutChangingOutput();
    testLegacyMigrationCreatesStableIndependentIds();
    std::cout << "All pedal instance state tests passed.\n";
    return EXIT_SUCCESS;
}
