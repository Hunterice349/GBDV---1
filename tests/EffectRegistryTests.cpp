#include "FX/EffectRegistry.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <string_view>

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
    require(catalogue.size() == 14, "Catalogue size must match the declared catalogue");

    for (std::size_t first = 0; first < catalogue.size(); ++first)
    {
        require(!catalogue[first].id.empty(), "Every effect must have a permanent ID");
        require(!catalogue[first].name.empty(), "Every effect must have a display name");
        require(!catalogue[first].category.empty(), "Every effect must have a category");

        for (std::size_t second = first + 1; second < catalogue.size(); ++second)
            require(catalogue[first].id != catalogue[second].id,
                    "Effect IDs must be unique");
    }
}

void testStableIdLookup()
{
    const auto* overdrive = ufx::findEffectById("fx.drive.overdrive");
    const auto* fuzz = ufx::findEffectById("fx.drive.fuzz");

    require(overdrive != nullptr && overdrive->name == "Overdrive",
            "Overdrive must be found by its stable ID");
    require(fuzz != nullptr && fuzz->name == "Fuzz",
            "Fuzz must be found by its stable ID");
    require(ufx::findEffectById("fx.drive.unknown") == nullptr,
            "Unknown IDs must return nullptr");
}

void testCaseInsensitiveSingleTermSearch()
{
    std::array<const ufx::EffectDescriptor*, 14> results {};
    const auto count = ufx::searchEffects("FUZZ", results);

    require(count == 1, "Case-insensitive Fuzz search must return one result");
    require(results[0]->id == "fx.drive.fuzz", "Fuzz search must return the Fuzz entry");
}

void testMultiTermSearchUsesAllTerms()
{
    std::array<const ufx::EffectDescriptor*, 14> results {};

    auto count = ufx::searchEffects("  FUZZ   shoegaze ", results);
    require(count == 1, "All query terms must match the same effect");
    require(results[0]->id == "fx.drive.fuzz", "Multi-term search must find Fuzz");

    count = ufx::searchEffects("drive guitar", results);
    require(count == 2, "Category and tag terms must find both drive effects");

    count = ufx::searchEffects("fuzz chorus", results);
    require(count == 0, "Terms belonging to different effects must not produce a false match");
}

void testEmptySearchReturnsWholeCatalogue()
{
    std::array<const ufx::EffectDescriptor*, 14> results {};

    require(ufx::searchEffects("", results) == results.size(),
            "Empty query must return the full catalogue");
    require(ufx::searchEffects(" \t\n ", results) == results.size(),
            "Whitespace-only query must return the full catalogue");
}

void testStatusFilteringAndAvailability()
{
    std::array<const ufx::EffectDescriptor*, 14> results {};

    const auto testedCount = ufx::searchEffects(
        "", ufx::EffectStatus::tested, results);
    require(testedCount == 2, "Only the two user-verified effects are tested");

    for (std::size_t index = 0; index < testedCount; ++index)
        require(ufx::isEffectAvailable(*results[index]),
                "Tested effects must be marked available");

    const auto plannedCount = ufx::searchEffects(
        "", ufx::EffectStatus::planned, results);
    require(plannedCount == 12, "All remaining catalogue entries are planned");

    for (std::size_t index = 0; index < plannedCount; ++index)
        require(!ufx::isEffectAvailable(*results[index]),
                "Planned effects must not be exposed as available");
}

void testResultCapacityIsAlwaysRespected()
{
    std::array<const ufx::EffectDescriptor*, 2> smallResults {};
    const auto count = ufx::searchEffects("", smallResults);

    require(count == smallResults.size(),
            "Search must stop exactly at the caller-provided result capacity");

    std::span<const ufx::EffectDescriptor*> noResults;
    require(ufx::searchEffects("", noResults) == 0,
            "An empty result span must safely return zero results");
}
} // namespace

int main()
{
    testCatalogueHasStableUniqueIds();
    testStableIdLookup();
    testCaseInsensitiveSingleTermSearch();
    testMultiTermSearchUsesAllTerms();
    testEmptySearchReturnsWholeCatalogue();
    testStatusFilteringAndAvailability();
    testResultCapacityIsAlwaysRespected();

    std::cout << "All Effect Registry tests passed.\n";
    return EXIT_SUCCESS;
}
