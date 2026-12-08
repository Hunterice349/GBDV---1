#pragma once

#include <cstddef>
#include <span>
#include <string_view>

namespace ufx
{
enum class EffectStatus
{
    planned,
    inDevelopment,
    implemented,
    tested
};

struct EffectDescriptor
{
    std::string_view id;
    std::string_view name;
    std::string_view category;
    std::string_view algorithmFamily;
    std::string_view tags;
    std::string_view description;
    EffectStatus status;
};

std::span<const EffectDescriptor> getEffectCatalogue() noexcept;
const EffectDescriptor* findEffectById(std::string_view id) noexcept;

// Search is offline, case-insensitive and allocation-free. Every whitespace-
// separated query term must match at least one metadata field. Results are
// written in catalogue order and never exceed the supplied span capacity.
std::size_t searchEffects(
    std::string_view query,
    std::span<const EffectDescriptor*> results) noexcept;

// The filtered overload applies an exact implementation-status filter.
std::size_t searchEffects(
    std::string_view query,
    EffectStatus requiredStatus,
    std::span<const EffectDescriptor*> results) noexcept;

// "implemented" and "tested" entries have functional DSP; "tested" additionally
// records the project's required validation milestone.
bool isEffectAvailable(const EffectDescriptor& effect) noexcept;
} // namespace ufx
