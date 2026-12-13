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
    require(catalogue.size() == 32, "Catalogue must contain exactly the 32 archived devices");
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
    require(ufx::findEffectById("fx.drive.overdrive") != nullptr, "Empress Drive ID lookup");
    require(ufx::findEffectById("fx.drive.fuzz") != nullptr, "Fuzz Face ID lookup");
    require(ufx::findEffectById("fx.drive.ibanez-ts9") != nullptr, "Ibanez TS9 archive entry");
    require(ufx::findEffectById("fx.time.boss-dd200") != nullptr, "BOSS DD-200 archive entry");
    require(ufx::findEffectById("fx.space.strymon-bigsky-mx") != nullptr, "BigSky MX archive entry");
    require(ufx::findEffectById("fx.mod.chorus") == nullptr,
            "Generic Chorus must not appear as a separate archive pedal");
    require(ufx::findEffectById("fx.drive.hard-clip") == nullptr,
            "Generic Hard Clip must not appear as a separate archive pedal");

    const auto* drive = ufx::findEffectById("fx.drive.overdrive");
    const auto* fuzz = ufx::findEffectById("fx.drive.fuzz");
    const auto* modulation = ufx::findEffectById("fx.mod.aitone-at03");
    require(drive != nullptr && drive->status == ufx::EffectStatus::tested,
            "Empress Drive remains the tested Drive implementation");
    require(fuzz != nullptr && fuzz->status == ufx::EffectStatus::tested,
            "Fuzz Face remains the tested Fuzz implementation");
    require(modulation != nullptr && modulation->status == ufx::EffectStatus::implemented,
            "AiTone AT-03 must be the one implemented multi-mode modulation pedal");
    require(ufx::isEffectAvailable(*drive) && ufx::isEffectAvailable(*fuzz)
                && ufx::isEffectAvailable(*modulation),
            "Only the tested Drive/Fuzz and implemented AT-03 devices are available");

    std::array<const ufx::EffectDescriptor*, 32> results {};
    require(ufx::searchEffects("FUZZ transistor", results) == 1,
            "Case-insensitive multi-term search must find the transistor Fuzz Face");
    require(results[0]->id == "fx.drive.fuzz", "Fuzz search result ID");
    require(ufx::searchEffects("BOSS DD-200", results) == 1,
            "Search must find the archived DD-200 model");
    require(results[0]->id == "fx.time.boss-dd200", "DD-200 search result ID");
    require(ufx::searchEffects("fuzz chorus", results) == 0,
            "Terms from different effects must not form a false match");
}

void testStatusFilteringAndCapacity()
{
    std::array<const ufx::EffectDescriptor*, 32> results {};
    require(ufx::searchEffects("", ufx::EffectStatus::tested, results) == 2,
            "Only Drive and Fuzz are marked tested");
    require(ufx::searchEffects("", ufx::EffectStatus::implemented, results) == 1,
            "Only the single AT-03 multi-mode pedal may be marked implemented");
    require(results[0]->id == "fx.mod.aitone-at03",
            "The implemented modulation entry must be the archived AiTone AT-03 device");
    require(ufx::searchEffects("", ufx::EffectStatus::inDevelopment, results) == 0,
            "No archived pedal is currently marked in development");
    require(ufx::searchEffects("", ufx::EffectStatus::planned, results) == 29,
            "The remaining twenty-nine archived devices must remain planned");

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
    require(categoryCount == 10, "Library categories must be derived from archived catalogue metadata");
    require(ufx::getLibraryNavigationEntryCount() == categoryCount + catalogue.size(),
            "Library sequence must contain one header per category and every effect");

    std::array<bool, 32> seenEffects {};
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
