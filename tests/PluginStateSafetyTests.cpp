#include "PluginStateSafety.h"
#include <array>
#include <cstdint>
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

void testDefaultOrderRoundTrip()
{
    std::uint64_t encoded = 0;
    require(gbdv::state::isValidPedalOrderCode(gbdv::state::defaultPedalOrderCode),
            "Factory pedal order must be valid");
    require(gbdv::state::decodePedalOrder(gbdv::state::defaultPedalOrderCode)
                == gbdv::state::defaultPedalOrder,
            "Factory pedal order must decode exactly");
    require(gbdv::state::encodePedalOrder(gbdv::state::defaultPedalOrder, encoded),
            "Factory pedal order must encode");
    require(encoded == gbdv::state::defaultPedalOrderCode,
            "Factory pedal order must round-trip exactly");
}

void testReorderedChainRoundTrip()
{
    constexpr std::array<int, 10> order { 12, 4, 2, 9, 0, 8, 6, 3, 10, 1 };
    std::uint64_t encoded = 0;
    require(gbdv::state::encodePedalOrder(order, encoded), "Valid reordered chain must encode");
    require(gbdv::state::isValidPedalOrderCode(encoded), "Encoded order must validate");
    require(gbdv::state::decodePedalOrder(encoded) == order, "Reordered chain must round-trip");
}

void testInvalidOrdersAreRejected()
{
    std::uint64_t encoded = 123;
    require(!gbdv::state::encodePedalOrder(
                std::array<int, 10> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 8 }, encoded),
            "Duplicate IDs must be rejected");
    require(!gbdv::state::encodePedalOrder(
                std::array<int, 10> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 13 }, encoded),
            "Out-of-range IDs must be rejected");
    require(!gbdv::state::encodePedalOrder(
                std::array<int, 10> { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1 }, encoded),
            "Negative IDs must be rejected");
    require(encoded == 123, "Rejected input must not overwrite packed output");
}

void testMalformedCodesFallBack()
{
    constexpr std::uint64_t duplicate = 0x9876542380ULL;
    constexpr std::uint64_t outOfRange = 0x98765423d0ULL;
    constexpr std::uint64_t tooWide = 0x1009876542310ULL;
    require(!gbdv::state::isValidPedalOrderCode(duplicate), "Packed duplicates must be rejected");
    require(!gbdv::state::isValidPedalOrderCode(outOfRange), "Out-of-range nibbles must be rejected");
    require(!gbdv::state::isValidPedalOrderCode(tooWide), "Over-wide packed values must be rejected");
    require(gbdv::state::normalisePedalOrderCode(duplicate)
                == gbdv::state::defaultPedalOrderCode,
            "Invalid packed order must normalise to factory order");
    require(gbdv::state::decodePedalOrder(tooWide) == gbdv::state::defaultPedalOrder,
            "Decoder must never expose invalid effect indices");
}

void testEffectMixAndSwitchFollowPedals()
{
    constexpr std::array<int, 10> order { 0, 3, 1, 2, 4, 5, 6, 7, 8, 9 };
    constexpr std::array<float, 10> mixes { 11, 22, 33, 44, 55, 66, 77, 88, 99, 100 };
    auto layout = gbdv::state::compactPedalChain(order, 0x0007u, mixes, 0x0005u);
    require(layout.activeCount == 3, "Three installed pedals must occupy the first three slots");
    require(layout.order[0] == 0 && layout.order[1] == 1 && layout.order[2] == 2,
            "Compaction must preserve active pedal order");
    require(layout.mixValues[0] == 11 && layout.mixValues[1] == 33 && layout.mixValues[2] == 44,
            "Compaction must carry each pedal MIX with its pedal");
    require((layout.enabledMask & 0x7u) == 0x3u,
            "Compaction must carry each pedal bypass state with its pedal");

    require(gbdv::state::swapPedalSlots(layout, 1, 2), "Active pedals must be movable");
    require(layout.order[0] == 0 && layout.order[1] == 2 && layout.order[2] == 1,
            "Pedal order must swap");
    require(layout.mixValues[0] == 11 && layout.mixValues[1] == 44 && layout.mixValues[2] == 33,
            "MIX values must follow pedals when reordered");
    require((layout.enabledMask & 0x7u) == 0x5u,
            "Switch states must follow pedals when reordered");
}

void testAppendAndRemoveKeepSlotsAligned()
{
    constexpr std::array<int, 10> order { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    constexpr std::array<float, 10> mixes { 10, 20, 30, 40, 50, 60, 70, 80, 90, 100 };
    auto layout = gbdv::state::compactPedalChain(order, 0x0003u, mixes, 0x0001u);
    require(gbdv::state::appendPedal(layout, 4), "An available effect must append");
    require(layout.activeCount == 3 && layout.order[2] == 4,
            "A new effect must occupy the next free slot");
    require(layout.mixValues[2] == 35.0f,
            "A newly inserted modulation effect must use its former default MIX");
    require((layout.enabledMask & 0x4u) != 0u,
            "A newly inserted effect must start enabled");

    require(gbdv::state::removePedal(layout, 1), "An installed effect must be removable");
    require(layout.activeCount == 2 && layout.order[0] == 0 && layout.order[1] == 4,
            "Removing a middle effect must close the slot gap");
    require(layout.mixValues[0] == 10 && layout.mixValues[1] == 100.0f,
            "Remaining MIX values must stay with their effects");
    require(layout.activeMask == 0x11u,
            "Only remaining effects may stay active");

    require(gbdv::state::appendPedal(layout, 12),
            "An effect outside the currently packed ten must still be addable");
    require(layout.order[2] == 12 && layout.activeMask == 0x1011u,
            "A new effect must replace an inactive packed entry without duplicating IDs");
    require(gbdv::state::removePedal(layout, 12),
            "A newly added unlisted effect must remain removable");
}

void testSingleWetMixCombinesLegacyStages()
{
    require(gbdv::state::combineWetMixPercent(80.0f, 50.0f) == 40.0f,
            "Legacy serial wet/dry stages must combine into one equivalent MIX");
    require(gbdv::state::defaultEffectMixPercent(2) == 35.0f
                && gbdv::state::defaultEffectMixPercent(12) == 100.0f,
            "New effects must retain their former default wet/dry balance");
    require(gbdv::state::combineWetMixPercent(100.0f, 100.0f) == 100.0f,
            "Full-wet stages must remain full wet");
    require(gbdv::state::combineWetMixPercent(-5.0f, 120.0f) == 0.0f,
            "Legacy MIX migration must clamp out-of-range values");
}

}

int main()
{
    testDefaultOrderRoundTrip();
    testReorderedChainRoundTrip();
    testInvalidOrdersAreRejected();
    testMalformedCodesFallBack();
    testEffectMixAndSwitchFollowPedals();
    testAppendAndRemoveKeepSlotsAligned();
    testSingleWetMixCombinesLegacyStages();
    std::cout << "All plugin state safety tests passed.\n";
    return EXIT_SUCCESS;
}
