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
}

int main()
{
    testDefaultOrderRoundTrip();
    testReorderedChainRoundTrip();
    testInvalidOrdersAreRejected();
    testMalformedCodesFallBack();
    std::cout << "All plugin state safety tests passed.\n";
    return EXIT_SUCCESS;
}
