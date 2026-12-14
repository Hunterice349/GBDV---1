#include "PedalInstanceState.h"
#include "PedalInstanceStateCodec.h"

#include <array>
#include <cstdint>

#include <cmath>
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

void testDuplicateModelsHaveIndependentIdentityAndParameters()
{
    gbdv::instance::ProjectState state;
    std::uint32_t first = 0, second = 0;
    require(gbdv::instance::append(state, "pedal.ibanez.ts9", &first), "append first TS9");
    require(gbdv::instance::append(state, "pedal.ibanez.ts9", &second), "append duplicate TS9");
    require(first != second, "duplicate models receive unique instance IDs");
    require(gbdv::instance::setParameter(state, first, 1, 0.25f), "set first drive");
    require(gbdv::instance::setParameter(state, second, 1, 0.80f), "set second drive");

    float a = 0.0f, b = 0.0f;
    require(gbdv::instance::getParameter(state, first, 1, a), "read first drive");
    require(gbdv::instance::getParameter(state, second, 1, b), "read second drive");
    require(std::abs(a - 0.25f) < 1.0e-6f && std::abs(b - 0.80f) < 1.0e-6f,
            "duplicate instances retain independent parameter values");
    require(gbdv::instance::isValid(state), "valid duplicate project state");
}

void testSlotOperationsPreserveInstanceState()
{
    gbdv::instance::ProjectState state;
    std::uint32_t drive = 0, fuzz = 0;
    require(gbdv::instance::append(state, "pedal.empress.drive", &drive), "append drive");
    require(gbdv::instance::append(state, "pedal.dunlop.fuzz-face-mini", &fuzz), "append fuzz");
    require(gbdv::instance::setMix(state, fuzz, 42.0f), "set slot mix");
    require(gbdv::instance::setEnabled(state, fuzz, false), "set slot bypass");
    require(gbdv::instance::setParameter(state, fuzz, 10, 0.66f), "set fuzz parameter");
    require(gbdv::instance::move(state, 1, 0), "move fuzz before drive");
    require(state.pedals[0].instanceId == fuzz && !state.pedals[0].enabled
            && std::abs(state.pedals[0].mixPercent - 42.0f) < 1.0e-6f,
            "reorder carries bypass and mix with the instance");
    require(gbdv::instance::removeAt(state, 0), "remove exact first slot");
    require(state.count == 1 && state.pedals[0].instanceId == drive,
            "removing duplicate slot preserves the other pedal");
    require(gbdv::instance::isValid(state), "state remains valid after slot operations");
}

void testCapacityAndMalformedValuesAreRejected()
{
    gbdv::instance::ProjectState state;
    for (std::size_t i = 0; i < gbdv::instance::maximumPedals; ++i)
        require(gbdv::instance::append(state, "pedal.test.same-model"), "append up to 12 pedals");
    require(!gbdv::instance::append(state, "pedal.test.overflow"), "reject thirteenth pedal");
    require(!gbdv::instance::setParameter(state, state.pedals[0].instanceId, 2,
                                          std::numeric_limits<float>::quiet_NaN()),
            "reject NaN parameter values");
    require(!gbdv::instance::setMix(state, state.pedals[0].instanceId,
                                    std::numeric_limits<float>::infinity()),
            "reject infinite mix values");
    require(gbdv::instance::isValid(state), "valid full project state");
    state.pedals[0].mixPercent = std::numeric_limits<float>::quiet_NaN();
    require(!gbdv::instance::isValid(state), "reject corrupted non-finite state");
}

void testModelIdBounds()
{
    gbdv::instance::ProjectState state;
    require(!gbdv::instance::append(state, "", nullptr), "reject empty model ID");
    require(!gbdv::instance::append(state, "pedal.id.that.is.deliberately.longer.than.the.fixed.storage.buffer",
                                    nullptr), "reject overlong model ID");

    gbdv::instance::ProjectState corrupted;
    corrupted.count = 1;
    corrupted.nextInstanceId = 2;
    corrupted.pedals[0].instanceId = 1;
    corrupted.pedals[0].modelId.fill('x');
    require(!gbdv::instance::isValid(corrupted),
            "reject model IDs without a terminating null byte");
}
void testPortableStateCodecRoundTripAndCorruption()
{
    gbdv::instance::ProjectState original;
    std::uint32_t driveA = 0, fuzz = 0, driveB = 0;
    require(gbdv::instance::append(original, "pedal.empress.drive", &driveA), "codec append Drive A");
    require(gbdv::instance::append(original, "pedal.dunlop.fuzz-face-mini", &fuzz), "codec append Fuzz");
    require(gbdv::instance::append(original, "pedal.empress.drive", &driveB), "codec append Drive B");
    require(gbdv::instance::setMix(original, driveA, 23.5f), "codec set first MIX");
    require(gbdv::instance::setMix(original, driveB, 81.0f), "codec set duplicate MIX");
    require(gbdv::instance::setEnabled(original, fuzz, false), "codec set bypass");
    require(gbdv::instance::setParameter(original, driveA, 1, 0.125f), "codec set first parameter");
    require(gbdv::instance::setParameter(original, driveB, 1, 0.875f), "codec set duplicate parameter");

    std::array<std::uint8_t, 4096> bytes {};
    std::size_t written = 0;
    const auto required = gbdv::instance::encodedSize(original);
    require(required > 16 && required < bytes.size(), "codec reports bounded encoded size");
    require(gbdv::instance::encodeState(original, bytes.data(), bytes.size(), written),
            "valid state encodes");
    require(written == required, "codec writes exact encoded size");

    gbdv::instance::ProjectState restored;
    require(gbdv::instance::decodeState(bytes.data(), written, restored),
            "valid state decodes");
    require(gbdv::instance::isValid(restored) && restored.count == original.count,
            "decoded state remains valid and preserves pedal count");
    require(restored.pedals[0].instanceId == driveA
            && restored.pedals[1].instanceId == fuzz
            && restored.pedals[2].instanceId == driveB,
            "codec preserves exact pedal order and identities");
    require(restored.pedals[0].mixPercent == 23.5f
            && restored.pedals[2].mixPercent == 81.0f
            && !restored.pedals[1].enabled,
            "codec preserves per-instance MIX and bypass");
    float first = 0.0f, duplicate = 0.0f;
    require(gbdv::instance::getParameter(restored, driveA, 1, first)
            && gbdv::instance::getParameter(restored, driveB, 1, duplicate),
            "codec restores parameters for both repeated models");
    require(first == 0.125f && duplicate == 0.875f,
            "codec preserves independent values for duplicate models");

    gbdv::instance::ProjectState untouched;
    require(gbdv::instance::append(untouched, "pedal.keep.state"), "prepare prior destination");
    const auto priorId = untouched.pedals[0].instanceId;
    require(!gbdv::instance::decodeState(bytes.data(), written - 1, untouched),
            "truncated state must be rejected");
    require(untouched.count == 0, "failed decode must not expose partial state");

    auto corrupted = bytes;
    corrupted[0] = 0;
    require(!gbdv::instance::decodeState(corrupted.data(), written, untouched),
            "invalid magic must be rejected");
    require(!gbdv::instance::encodeState(original, bytes.data(), required - 1, written),
            "undersized output buffer must be rejected");
    (void) priorId;
}

}

int main()
{
    testDuplicateModelsHaveIndependentIdentityAndParameters();
    testSlotOperationsPreserveInstanceState();
    testCapacityAndMalformedValuesAreRejected();
    testModelIdBounds();
    testPortableStateCodecRoundTripAndCorruption();
    std::cout << "All pedal instance state tests passed.\n";
    return EXIT_SUCCESS;
}
