#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gbdv::instance
{
inline constexpr std::size_t maximumPedals = 12;
inline constexpr std::size_t maximumModelIdLength = 48;
inline constexpr std::size_t maximumParametersPerPedal = 16;
inline constexpr std::uint32_t stateVersion = 1;

struct ParameterValue
{
    std::uint32_t key = 0;
    float value = 0.0f;
};

struct PedalState
{
    std::uint32_t instanceId = 0;
    std::array<char, maximumModelIdLength> modelId {};
    std::array<ParameterValue, maximumParametersPerPedal> parameters {};
    std::uint8_t parameterCount = 0;
    float mixPercent = 100.0f;
    bool enabled = true;
};

struct ProjectState
{
    std::array<PedalState, maximumPedals> pedals {};
    std::size_t count = 0;
    std::uint32_t nextInstanceId = 1;
    std::uint32_t version = stateVersion;
};

inline std::string_view getModelId(const PedalState& pedal) noexcept
{
    const auto end = std::find(pedal.modelId.begin(), pedal.modelId.end(), '\0');
    return { pedal.modelId.data(), static_cast<std::size_t>(end - pedal.modelId.begin()) };
}

inline bool setModelId(PedalState& pedal, std::string_view modelId) noexcept
{
    if (modelId.empty() || modelId.size() >= maximumModelIdLength)
        return false;
    pedal.modelId.fill('\0');
    std::copy(modelId.begin(), modelId.end(), pedal.modelId.begin());
    return true;
}

inline bool containsInstance(const ProjectState& state, std::uint32_t instanceId) noexcept
{
    if (instanceId == 0 || state.count > maximumPedals)
        return false;
    for (std::size_t i = 0; i < state.count; ++i)
        if (state.pedals[i].instanceId == instanceId)
            return true;
    return false;
}

inline bool isValid(const ProjectState& state) noexcept
{
    if (state.version != stateVersion || state.count > maximumPedals || state.nextInstanceId == 0)
        return false;

    for (std::size_t i = 0; i < state.count; ++i)
    {
        const auto& pedal = state.pedals[i];
        const auto modelId = getModelId(pedal);
        if (pedal.instanceId == 0 || modelId.empty() || modelId.size() >= maximumModelIdLength
            || !std::isfinite(pedal.mixPercent)
            || pedal.mixPercent < 0.0f || pedal.mixPercent > 100.0f
            || pedal.parameterCount > maximumParametersPerPedal)
            return false;

        for (std::size_t p = 0; p < pedal.parameterCount; ++p)
        {
            if (pedal.parameters[p].key == 0 || !std::isfinite(pedal.parameters[p].value))
                return false;
            for (std::size_t q = p + 1; q < pedal.parameterCount; ++q)
                if (pedal.parameters[p].key == pedal.parameters[q].key)
                    return false;
        }

        for (std::size_t j = i + 1; j < state.count; ++j)
            if (pedal.instanceId == state.pedals[j].instanceId)
                return false;
    }
    return true;
}

inline bool append(ProjectState& state, std::string_view modelId,
                   std::uint32_t* createdId = nullptr) noexcept
{
    if (state.version != stateVersion || state.count > maximumPedals\n        || state.count >= maximumPedals || state.nextInstanceId == 0
        || modelId.empty() || modelId.size() >= maximumModelIdLength)
        return false;

    auto candidate = state.nextInstanceId;
    for (std::size_t attempt = 0; attempt <= maximumPedals; ++attempt)
    {
        if (candidate == 0)
            candidate = 1;
        if (!containsInstance(state, candidate))
            break;
        ++candidate;
    }
    if (containsInstance(state, candidate))
        return false;

    PedalState pedal;
    pedal.instanceId = candidate;
    if (!setModelId(pedal, modelId))
        return false;

    state.pedals[state.count++] = pedal;
    state.nextInstanceId = candidate + 1;
    if (state.nextInstanceId == 0)
        state.nextInstanceId = 1;
    if (createdId != nullptr)
        *createdId = candidate;
    return true;
}

inline bool removeAt(ProjectState& state, std::size_t index) noexcept
{
    if (state.count > maximumPedals || index >= state.count)
        return false;
    for (std::size_t i = index; i + 1 < state.count; ++i)
        state.pedals[i] = state.pedals[i + 1];
    state.pedals[--state.count] = {};
    return true;
}

inline bool move(ProjectState& state, std::size_t from, std::size_t to) noexcept
{
    if (state.count > maximumPedals || from >= state.count || to >= state.count)
        return false;
    if (from == to)
        return true;
    const auto moving = state.pedals[from];
    if (from < to)
        for (std::size_t i = from; i < to; ++i)
            state.pedals[i] = state.pedals[i + 1];
    else
        for (std::size_t i = from; i > to; --i)
            state.pedals[i] = state.pedals[i - 1];
    state.pedals[to] = moving;
    return true;
}

inline bool setMix(ProjectState& state, std::uint32_t instanceId, float mixPercent) noexcept
{
    if (state.version != stateVersion || state.count > maximumPedals || instanceId == 0 || !std::isfinite(mixPercent))
        return false;
    for (std::size_t i = 0; i < state.count; ++i)
        if (state.pedals[i].instanceId == instanceId)
        {
            state.pedals[i].mixPercent = std::clamp(mixPercent, 0.0f, 100.0f);
            return true;
        }
    return false;
}

inline bool setEnabled(ProjectState& state, std::uint32_t instanceId, bool enabled) noexcept
{
    if (state.count > maximumPedals || instanceId == 0)
        return false;
    for (std::size_t i = 0; i < state.count; ++i)
        if (state.pedals[i].instanceId == instanceId)
        {
            state.pedals[i].enabled = enabled;
            return true;
        }
    return false;
}

inline bool setParameter(ProjectState& state, std::uint32_t instanceId,
                         std::uint32_t key, float value) noexcept
{
    if (state.version != stateVersion || state.count > maximumPedals || instanceId == 0 || key == 0 || !std::isfinite(value))
        return false;
    for (std::size_t i = 0; i < state.count; ++i)
    {
        auto& pedal = state.pedals[i];
        if (pedal.instanceId != instanceId)
            continue;
        if (pedal.parameterCount > maximumParametersPerPedal)
            return false;
        for (std::size_t p = 0; p < pedal.parameterCount; ++p)
            if (pedal.parameters[p].key == key)
            {
                pedal.parameters[p].value = value;
                return true;
            }
        if (pedal.parameterCount >= maximumParametersPerPedal)
            return false;
        pedal.parameters[pedal.parameterCount++] = { key, value };
        return true;
    }
    return false;
}

inline bool getParameter(const ProjectState& state, std::uint32_t instanceId,
                         std::uint32_t key, float& value) noexcept
{
    if (state.version != stateVersion || state.count > maximumPedals || instanceId == 0 || key == 0)
        return false;
    for (std::size_t i = 0; i < state.count; ++i)
        if (state.pedals[i].instanceId == instanceId)
        {
            if (state.pedals[i].parameterCount > maximumParametersPerPedal)
                return false;
            for (std::size_t p = 0; p < state.pedals[i].parameterCount; ++p)
                if (state.pedals[i].parameters[p].key == key)
                {
                    value = state.pedals[i].parameters[p].value;
                    return true;
                }
        }
    return false;
}
} // namespace gbdv::instance
