#include "PedalboardProjectModel.h"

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

void testTwoMixBusesAreIndependent()
{
    gbdv::board::PedalboardProject project;
    require(gbdv::board::setMix(project, 0, 25.0f), "set first MIX bus");
    require(gbdv::board::setMix(project, 1, 80.0f), "set second MIX bus");
    require(project.mixBuses[0].mixPercent == 25.0f
            && project.mixBuses[1].mixPercent == 80.0f,
            "MIX buses must retain independent values");

    require(gbdv::board::setEnabled(project, 0, false), "bypass first MIX bus");
    require(!project.mixBuses[0].enabled,
            "first MIX footswitch must bypass only its own bus");
    require(project.mixBuses[1].enabled,
            "first MIX footswitch must not bypass the second bus");
    require(!gbdv::board::setMix(project, 2, 50.0f),
            "reject MIX bus index outside the two-bus model");
    require(!gbdv::board::setMix(project, 1,
                std::numeric_limits<float>::quiet_NaN()),
            "reject non-finite MIX bus values");
    require(gbdv::board::setMix(project, 1, 150.0f),
            "clamp finite MIX bus values to the legal range");
    require(project.mixBuses[1].mixPercent == 100.0f,
            "MIX bus percentage must remain bounded");
}

void testMixBusSignalAndFiniteSafety()
{
    gbdv::board::MixBus bus;
    require(std::abs(gbdv::board::processMixBus(bus, 0.2f, 0.8f) - 0.8f) < 1.0e-6f,
            "100 percent MIX must output wet signal");
    bus.mixPercent = 0.0f;
    require(std::abs(gbdv::board::processMixBus(bus, 0.2f, 0.8f) - 0.2f) < 1.0e-6f,
            "zero percent MIX must output dry signal");
    bus.enabled = false;
    require(std::abs(gbdv::board::processMixBus(bus, 0.2f, 0.8f) - 0.2f) < 1.0e-6f,
            "disabled MIX bus must pass dry signal");
    bus.enabled = true;
    bus.mixPercent = 100.0f;
    require(gbdv::board::processMixBus(bus,
                std::numeric_limits<float>::quiet_NaN(), 0.5f) == 0.5f,
            "non-finite dry input must be made safe");
    require(gbdv::board::processMixBus(bus, 0.5f,
                std::numeric_limits<float>::infinity()) == 0.0f,
            "non-finite wet input must be made safe");
}

void testBoardNameAndTwelvePedalCapacity()
{
    gbdv::board::PedalboardProject project;
    require(gbdv::board::setName(project, "Studio Board A"), "set board name");
    require(gbdv::board::getName(project) == "Studio Board A", "read board name");
    require(!gbdv::board::setName(project, ""), "reject empty board name");

    for (std::size_t i = 0; i < gbdv::chain::maximumPedals; ++i)
        require(gbdv::chain::append(project.chain,
                    static_cast<int>(i % gbdv::chain::effectTypeCount)),
                "board must accept up to twelve pedal instances");
    require(!gbdv::chain::append(project.chain, 0),
            "board must reject a thirteenth pedal");
    require(gbdv::board::isValid(project), "full project must be valid");
}
}

int main()
{
    testTwoMixBusesAreIndependent();
    testMixBusSignalAndFiniteSafety();
    testBoardNameAndTwelvePedalCapacity();
    std::cout << "All pedalboard project model tests passed.\n";
    return EXIT_SUCCESS;
}
