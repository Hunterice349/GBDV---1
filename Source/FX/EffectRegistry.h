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
std::size_t searchEffects(std::string_view query, std::span<const EffectDescriptor*> results) noexcept;
} // namespace ufx
