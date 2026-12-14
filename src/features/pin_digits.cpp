#include "features/pin_digits.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::pin_digits {

namespace {

constexpr Field<std::uint32_t> digit_count{0xC};
constexpr std::uint32_t pin_length = 4;

struct CountChange {
    std::uintptr_t pin;
    std::uint32_t from;
    std::uint64_t update;
};

std::uintptr_t g_all_digits_typed_return = 0;
UpdateCount g_updates = nullptr;
safetyhook::MidHook g_digit_entry_hook;
safetyhook::MidHook g_digit_entry_done_hook;
safetyhook::MidHook g_all_digits_typed_hook;
std::optional<std::uint32_t> g_count_before_entry;
std::optional<CountChange> g_change;

void on_digit_entry(safetyhook::Context& ctx)
{
    g_count_before_entry = digit_count.get(ctx.esi);
}

void on_digit_entry_done(safetyhook::Context& ctx)
{
    if (g_count_before_entry && digit_count.get(ctx.esi) != *g_count_before_entry) {
        g_change = CountChange{ctx.esi, *g_count_before_entry, g_updates()};
    }
    g_count_before_entry.reset();
}

void on_all_digits_typed(safetyhook::Context& ctx)
{
    if (g_change && g_change->pin == ctx.eax && machine_handover::later_in_same_frame(g_change->update, g_updates())) {
        ctx.eax = g_change->from >= pin_length ? 1 : 0;
        ctx.eip = game::address(g_all_digits_typed_return);
    }
}

}

bool install(const Layout& layout, UpdateCount updates)
{
    const std::array sites{layout.digit_entry, layout.digit_entry_done, layout.all_digits_typed};
    if (!std::ranges::all_of(sites, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    g_all_digits_typed_return = layout.all_digits_typed_return;
    g_updates = updates;
    g_digit_entry_hook = game::mid_hook_at(layout.digit_entry, on_digit_entry);
    g_digit_entry_done_hook = game::mid_hook_at(layout.digit_entry_done, on_digit_entry_done);
    g_all_digits_typed_hook = game::mid_hook_at(layout.all_digits_typed, on_all_digits_typed);
    return g_digit_entry_hook && g_digit_entry_done_hook && g_all_digits_typed_hook;
}

}
