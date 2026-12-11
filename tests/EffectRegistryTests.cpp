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
    const auto* compressor = ufx::findEffectById("fx.dynamics.compressor");
    require(compressor != nullptr && compressor->status == ufx::EffectStatus::implemented
                && ufx::isEffectAvailable(*compressor),
            "Compressor must be an available catalogue module");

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
    // The result span must hold every catalogue entry so status counts are complete.
    std::array<const ufx::EffectDescriptor*, 20> results {};
    require(ufx::searchEffects("", ufx::EffectStatus::tested, results) == 2,
            "Only Overdrive and Fuzz remain user-tested");
    require(ufx::searchEffects("", ufx::EffectStatus::implemented, results) == 11,
            "All eleven implemented DSP effects must be returned");
    require(ufx::searchEffects("", ufx::EffectStatus::inDevelopment, results) == 0,
            "No integrated pedal DSP module should remain in development");
    require(ufx::searchEffects("", ufx::EffectStatus::planned, results) == 7,
            "Seven remaining catalogue entries must stay planned");

    std::array<const ufx::EffectDescriptor*, 2> small {};
    require(ufx::searchEffects("", small) == small.size(),
            "Search must respect result capacity");
    std::span<const ufx::EffectDescriptor*> empty;
    require(ufx::searchEffects("", empty) == 0, "Empty result span must be safe");
}


void testSingleEncoderLibrarySequence()
{
    const auto catalogue = ufx::getEffectCatalogue();
    const auto categoryCount = ufx::getLibraryCategoryCount();
    require(categoryCount == 9, "Library categories must be derived from catalogue metadata");
    require(ufx::getLibraryNavigationEntryCount() == categoryCount + catalogue.size(),
            "Library sequence must contain one header per category and every effect");

    std::array<bool, 20> seenEffects {};
    std::size_t categoryHeaders = 0;
    std::size_t effectEntries = 0;
    std::string_view previousCategory;

    for (std::size_t position = 0;
         position < ufx::getLibraryNavigationEntryCount(); ++position)
    {
        ufx::LibraryNavigationEntry entry;
        require(ufx::getLibraryNavigationEntry(position, entry),
                "Every valid library position must resolve");
        if (entry.kind == ufx::LibraryEntryKind::category)
        {
            require(entry.effect == nullptr, "Category header must not reference an effect");
            require(!entry.category.empty(), "Category header needs a display name");
            require(entry.category != previousCategory,
                    "Adjacent category headers must not be duplicated");
            previousCategory = entry.category;
            ++categoryHeaders;
        }
        else
        {
            require(entry.effect != nullptr, "Effect entry must reference its descriptor");
            require(entry.effect->category == entry.category,
                    "Effect entry must stay inside its category section");
            const auto* begin = catalogue.data();
            const auto index = static_cast<std::size_t>(entry.effect - begin);
            require(index < catalogue.size(), "Effect pointer must belong to the catalogue");
            require(!seenEffects[index], "Each catalogue effect must appear exactly once");
            seenEffects[index] = true;
            ++effectEntries;
        }
    }

    require(categoryHeaders == categoryCount, "Every category must have one header");
    require(effectEntries == catalogue.size(), "Every catalogue effect must be browsable");
    ufx::LibraryNavigationEntry invalid;
    require(!ufx::getLibraryNavigationEntry(ufx::getLibraryNavigationEntryCount(), invalid),
            "Out-of-range library positions must fail safely");
}
}

int main()
{
    testCatalogueHasStableUniqueIds();
    testLookupAndSearch();
    testStatusFilteringAndCapacity();
    testSingleEncoderLibrarySequence();
    std::cout << "All Effect Registry tests passed.\n";
    return EXIT_SUCCESS;
}
