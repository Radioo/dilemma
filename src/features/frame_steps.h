#pragma once

#include "features/machine_handover.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace dilemma::frame_steps {

struct Step {
    CodeSite site;
    std::uintptr_t after;
};

struct Addition {
    CodeSite site;
    std::uintptr_t safetyhook::Context::* object;
    Field<std::int32_t> counter;
    std::int32_t amount;
};

using Updates = std::uint64_t (*)();

inline void leave_out(safetyhook::Context& ctx, const Step& step)
{
    ctx.eip = game::address(step.after);
}

inline void leave_out(safetyhook::Context& ctx, const Addition& addition)
{
    const std::uintptr_t object = ctx.*addition.object;
    addition.counter.set(object, addition.counter.get(object) - addition.amount);
}

template <const auto& Rows, Updates CurrentUpdate, std::size_t Index> void on_row(safetyhook::Context& ctx)
{
    if (!machine_handover::frame_start(CurrentUpdate())) {
        leave_out(ctx, Rows[Index]);
    }
}

template <const auto& Rows, Updates CurrentUpdate, std::size_t Size>
bool install(std::array<safetyhook::MidHook, Size>& hooks)
{
    static_assert(Rows.size() == Size);
    if (!std::ranges::all_of(Rows, [](const auto& row) { return game::matches(row.site); })) {
        return false;
    }
    [&hooks]<std::size_t... Index>(std::index_sequence<Index...>) {
        ((hooks[Index] = game::mid_hook_at(Rows[Index].site, on_row<Rows, CurrentUpdate, Index>)), ...);
    }(std::make_index_sequence<Size>{});
    return std::ranges::all_of(hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

}
