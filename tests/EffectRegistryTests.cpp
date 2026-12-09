#include "FX/EffectRegistry.h"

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

void testCatalogueHasStableUniqueIds()
{
    const auto catalogue = ufx::getEffectCatalogue();
    require(catalogue.size() == 20, "Catalogue size must match declared entries");
    for (std::size_t first = 0; first < catalogue.size(); ++first)
    {
        require(!catalogue[first].id.empty(), "Every effect needs a permanent ID");
        require(!catalogue[first].name.empty(), "Every effect needs a display name");
        require(!catalogue[first].category.empty(), "Every effect needs a category");
        for (std::size_t second = first + 1; second < catalogue.size(); ++second)
            require(catalogue[first].id != catalogue[second].id, "Effect IDs must be unique");
    }
}

void testLookupAndSearch()
{
    require(ufx::findEffectById("fx.drive.overdrive") != nullptr, "Overdrive ID lookup");
    require(ufx::findEffectById("fx.drive.fuzz") != nullptr, "Fuzz ID lookup");
    const auto* chorus = ufx::findEffectById("fx.mod.chorus");
    require(chorus != nullptr && chorus->status == ufx::EffectStatus::implemented,
            "Chorus must be registered as implemented");
    require(ufx::isEffectAvailable(*chorus), "Implemented Chorus must be available");
    const auto* cabinet = ufx::findEffectById("fx.amp.cabinet");
    require(cabinet != nullptr && ufx::isEffectAvailable(*cabinet), "Amp & Cabinet must be available");

    std::array<const ufx::EffectDescriptor*, 20> results {};
    require(ufx::searchEffects("FUZZ shoegaze", results) == 1,
            "Case-insensitive multi-term search must find Fuzz");
    require(results[0]->id == "fx.drive.fuzz", "Fuzz search result ID");
    require(ufx::searchEffects("modulation chorus", results) == 1,
            "Chorus metadata search must find the Chorus entry");
    require(ufx::searchEffects("fuzz chorus", results) == 0,
            "Terms from different effects must not form a false match");
}

void testStatusFilteringAndCapacity()
{
    // The status-filtered query must have room for every planned entry.
    // Keeping this capacity tied to the current catalogue avoids truncating
    // the expected count as new effects are added.
    std::array<const ufx::EffectDescriptor*, 20> results {};
    require(ufx::searchEffects("", ufx::EffectStatus::tested, results) == 2,
            "Only Overdrive and Fuzz remain user-tested");
    require(ufx::searchEffects("", ufx::EffectStatus::implemented, results) == 9,
            "Chorus, Hard Clip and six new pedal DSP modules are implemented");
    require(ufx::searchEffects("", ufx::EffectStatus::inDevelopment, results) == 0,
            "No integrated pedal DSP module should remain in development");
    require(ufx::searchEffects("", ufx::EffectStatus::planned, results) == 9,
            "Unimplemented catalogue entries must remain planned");

    std::array<const ufx::EffectDescriptor*, 2> small {};
    require(ufx::searchEffects("", small) == small.size(),
            "Search must respect result capacity");
    std::span<const ufx::EffectDescriptor*> empty;
    require(ufx::searchEffects("", empty) == 0, "Empty result span must be safe");
}
}

int main()
{
    testCatalogueHasStableUniqueIds();
    testLookupAndSearch();
    testStatusFilteringAndCapacity();
    std::cout << "All Effect Registry tests passed.\n";
    return EXIT_SUCCESS;
}
