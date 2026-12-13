#include "PluginStateSafety.h"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace gbdv::state;

void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testLegacyOrderRoundTrip()
{
    std::uint64_t encoded = 0;
    require(isValidPedalOrderCode(defaultPedalOrderCode), "Factory pedal order must be valid");
    require(decodePedalOrder(defaultPedalOrderCode) == defaultPedalOrder,
            "Factory pedal order must decode exactly");
    require(encodePedalOrder(defaultPedalOrder, encoded), "Factory pedal order must encode");
    require(encoded == defaultPedalOrderCode, "Factory pedal order must round-trip exactly");
}

void testDuplicateTypesAreValidIndependentSlots()
{
    constexpr std::array<int, 10> order { 0, 1, 0, 3, 4, 5, 6, 7, 8, 9 };
    std::uint64_t encoded = 0;
    require(encodePedalOrder(order, encoded), "Repeated effect types must encode");
    require(isValidPedalOrderCodeAllowDuplicates(encoded),
            "The new slot codec must validate repeated effect types");
    require(decodePedalOrderAllowDuplicates(encoded) == order,
            "Repeated effect types must round-trip through the slot codec");
    require(!isValidPedalOrderCode(encoded),
            "The legacy single-instance decoder must reject duplicates until DSP instances are independent");
}

void testMalformedOrdersAreRejected()
{
    std::uint64_t encoded = 123;
    require(!encodePedalOrder(std::array<int, 10> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 13 }, encoded),
            "Out-of-range effect IDs must be rejected");
    require(!encodePedalOrder(std::array<int, 10> { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1 }, encoded),
            "Negative effect IDs must be rejected");
    require(encoded == 123, "Rejected input must not overwrite packed output");
    require(!isValidPedalOrderCodeAllowDuplicates(0x98765423d0ULL),
            "Out-of-range nibbles must be rejected");
    require(!isValidPedalOrderCode(0x1009876542310ULL), "Over-wide packed values must be rejected");
}

void testCompactionKeepsDuplicateInstancesAndSlotState()
{
    constexpr std::array<int, 10> order { 0, 1, 0, 2, 3, 4, 5, 6, 7, 8 };
    constexpr std::array<float, 10> mixes { 11, 22, 33, 44, 55, 66, 77, 88, 99, 100 };
    auto layout = compactPedalChainBySlots(order, 0x0005u, mixes, 0x0001u);
    require(layout.activeCount == 2, "Two occupied slots must remain active");
    require(layout.order[0] == 0 && layout.order[1] == 0,
            "Compaction must preserve duplicate effect types");
    require(layout.mixValues[0] == 11 && layout.mixValues[1] == 33,
            "Each duplicate must retain its own MIX");
    require(layout.activeSlotMask == 0x0003u, "Occupied slots must compact to the front");
    require((layout.enabledMask & 0x0003u) == 0x0001u,
            "Each duplicate must retain its own bypass state");
    require(layout.activeMask == 0x0001u,
            "Legacy effect mask must report the installed effect type");
}

void testAppendAndRemoveExactDuplicateSlot()
{
    constexpr std::array<int, 10> order { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    constexpr std::array<float, 10> mixes { 10, 20, 30, 40, 50, 60, 70, 80, 90, 100 };
    auto layout = compactPedalChainBySlots(order, 0x0003u, mixes, 0x0001u);
    require(appendPedal(layout, 0), "An already-installed effect type must append as a new instance");
    require(layout.activeCount == 3 && layout.order[2] == 0,
            "Duplicate instance must occupy its own chain slot");
    require(layout.mixValues[2] == 100.0f, "New instance must receive its own default MIX");
    layout.mixValues[2] = 63.0f;
    require(swapPedalSlots(layout, 0, 2), "Duplicate instances must be reorderable");
    require(layout.mixValues[0] == 63.0f && layout.mixValues[2] == 10.0f,
            "MIX values must follow their individual slots");
    require(removePedalAtSlot(layout, 0), "A specific duplicate slot must be removable");
    require(layout.activeCount == 2 && layout.order[0] == 1 && layout.order[1] == 0,
            "Removing one duplicate must leave the other instance installed");
    require(layout.mixValues[1] == 10.0f, "Remaining instance must retain its MIX");
    require(layout.activeMask == 0x0003u, "Legacy type mask must be recomputed after removal");
    require(!removePedalAtSlot(layout, 9), "Out-of-range slot removal must fail safely");
}

void testAppendKeepsTheTenTypeOrderValid()
{
    constexpr std::array<int, 10> order { 0, 1, 3, 2, 4, 5, 6, 7, 8, 9 };
    constexpr std::array<float, 10> mixes { 11, 22, 33, 44, 55, 66, 77, 88, 99, 100 };
    auto layout = compactPedalChain(order, 0x0007u, mixes, 0x03ffu);

    // Phaser (effect 4) is reserved at position 4, but the next free slot is 3.
    // It must be swapped forward rather than copied over the existing entry.
    require(appendPedal(layout, 4), "An inactive catalogue effect must be appendable");
    require(layout.order[3] == 4 && layout.order[4] == 3,
            "Appending a reserved inactive effect must swap it into the next free slot");
    std::uint64_t encoded = 0;
    require(encodePedalOrder(layout.order, encoded),
            "Appending an inactive effect must leave the order encodable");
    require(isValidPedalOrderCode(encoded),
            "Appending an inactive effect must not create duplicate effect identities");

    // Effects outside the current ten-entry order replace only the free entry.
    auto second = compactPedalChain(order, 0x0007u, mixes, 0x03ffu);
    require(appendPedal(second, 10), "An effect outside the reserved order must be appendable");
    require(second.order[3] == 10, "A new effect must occupy the next free slot");
    require(encodePedalOrder(second.order, encoded) && isValidPedalOrderCode(encoded),
            "Adding an unreserved effect must preserve a valid unique order");
}

void testLegacyCompactionAndRemoval()
{
    constexpr std::array<int, 10> order { 0, 3, 1, 2, 4, 5, 6, 7, 8, 9 };
    constexpr std::array<float, 10> mixes { 11, 22, 33, 44, 55, 66, 77, 88, 99, 100 };
    auto layout = compactPedalChain(order, 0x0007u, mixes, 0x0005u);
    require(layout.activeCount == 3, "Legacy type mask must still restore three unique effects");
    require(layout.order[0] == 0 && layout.order[1] == 1 && layout.order[2] == 2,
            "Legacy compaction must preserve active effect order");
    require(removePedal(layout, 1), "Legacy remove-by-type API must remain available");
    require(layout.activeCount == 2 && layout.order[0] == 0 && layout.order[1] == 2,
            "Legacy remove-by-type must remove the first matching active instance");
}

void testMixMigration()
{
    require(combineWetMixPercent(80.0f, 50.0f) == 40.0f,
            "Legacy serial wet/dry stages must combine into one equivalent MIX");
    require(defaultEffectMixPercent(2) == 35.0f && defaultEffectMixPercent(12) == 100.0f,
            "New effects must retain their former default wet/dry balance");
    require(combineWetMixPercent(100.0f, 100.0f) == 100.0f,
            "Full-wet stages must remain full wet");
    require(combineWetMixPercent(-5.0f, 120.0f) == 0.0f,
            "Legacy MIX migration must clamp out-of-range values");
}
}

int main()
{
    testLegacyOrderRoundTrip();
    testDuplicateTypesAreValidIndependentSlots();
    testMalformedOrdersAreRejected();
    testCompactionKeepsDuplicateInstancesAndSlotState();
    testAppendAndRemoveExactDuplicateSlot();
    testAppendKeepsTheTenTypeOrderValid();
    testLegacyCompactionAndRemoval();
    testMixMigration();
    std::cout << "All plugin state safety tests passed.\n";
    return EXIT_SUCCESS;
}
