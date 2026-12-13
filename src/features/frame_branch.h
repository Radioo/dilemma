#pragma once

#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma::frame_branch {

enum class Branch {
    less,
    greater_or_equal,
    not_equal,
    greater,
    less_or_equal
};

struct Row {
    CodeSite compare{};
    std::uintptr_t safetyhook::Context::* base{};
    std::optional<std::int32_t> displacement;
    std::int32_t updates{};
    Branch branch{};
    std::uintptr_t taken_rva{};
    std::uintptr_t fallthrough_rva{};
};

struct VariableRow {
    CodeSite compare;
    std::uintptr_t safetyhook::Context::* counter_base;
    std::int32_t counter_displacement;
    std::uintptr_t safetyhook::Context::* frames;
    Branch branch;
    std::uintptr_t taken_rva;
    std::uintptr_t fallthrough_rva;
};

inline constexpr std::int32_t updates_per_frame = 2;

using Ctx = safetyhook::Context;

[[nodiscard]] constexpr bool taken(Branch branch, std::int32_t value, std::int32_t limit)
{
    switch (branch) {
    case Branch::less:
        return value < limit;
    case Branch::greater_or_equal:
        return value >= limit;
    case Branch::not_equal:
        return value != limit;
    case Branch::greater:
        return value > limit;
    case Branch::less_or_equal:
        return value <= limit;
    }
    return false;
}

template <const auto& Rows, std::size_t Index> void on_row(safetyhook::Context& ctx)
{
    constexpr Row row = Rows[Index];
    const std::uintptr_t base = ctx.*row.base;
    const std::int32_t value
        = row.displacement ? read<std::int32_t>(base + *row.displacement) : static_cast<std::int32_t>(base);
    ctx.eip = game::address(taken(row.branch, value, row.updates) ? row.taken_rva : row.fallthrough_rva);
}

template <const auto& Rows, std::size_t Index> void on_variable_row(safetyhook::Context& ctx)
{
    constexpr VariableRow row = Rows[Index];
    const auto value = read<std::int32_t>(ctx.*row.counter_base + row.counter_displacement);
    const bool last_update_counts = row.branch == Branch::greater || row.branch == Branch::less_or_equal;
    const std::int32_t limit = static_cast<std::int32_t>(ctx.*row.frames) * updates_per_frame
        + (last_update_counts ? updates_per_frame - 1 : 0);
    ctx.eip = game::address(taken(row.branch, value, limit) ? row.taken_rva : row.fallthrough_rva);
}

template <const auto& Rows> [[nodiscard]] bool all_match()
{
    return std::ranges::all_of(Rows, [](const auto& row) { return game::matches(row.compare); });
}

template <const auto& Rows, std::size_t... Index>
void install(std::array<safetyhook::MidHook, sizeof...(Index)>& hooks, std::index_sequence<Index...>)
{
    ((hooks[Index] = game::mid_hook_at(Rows[Index].compare, on_row<Rows, Index>)), ...);
}

template <const auto& Rows, std::size_t... Index>
void install_variable(std::array<safetyhook::MidHook, sizeof...(Index)>& hooks, std::index_sequence<Index...>)
{
    ((hooks[Index] = game::mid_hook_at(Rows[Index].compare, on_variable_row<Rows, Index>)), ...);
}

}
