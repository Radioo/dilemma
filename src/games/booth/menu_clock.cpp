#include "games/booth/menu_clock.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <utility>

namespace dilemma::booth::menu_clock {

namespace {

constexpr CodeSite clock_sample{0x4ECB0, {0x83, 0xEC, 0x0C, 0x8D, 0x04}};

struct ElapsedUpdate {
    CodeSite site;
    std::uintptr_t skipped;
};

constexpr std::array elapsed_updates{
    ElapsedUpdate{{0x4EDCB, {0x80, 0x7E, 0x24, 0x00, 0x74}}, 0x4EDF1},
    ElapsedUpdate{{0x5D662, {0xE8, 0x39, 0x16, 0xFF, 0xFF}}, 0x5D66D},
};

constexpr CodeSite timer_update{0x4EDC0, {0x83, 0xEC, 0x0C, 0x53, 0x55}};
constexpr CodeSite wrap_check{0x4F026, {0xB8, 0xD3, 0x4D, 0x62, 0x10}};
constexpr CodeSite remaining_read{0x4F1A0, {0x8B, 0x40, 0x30, 0xC3, 0xCC}};
constexpr Field<std::uint32_t> remaining{0x30};
constexpr Field<std::uint32_t> last_seconds{0x3C};
constexpr Field<std::uint32_t> last_clip_frame{0x40};

using Reader = std::pair<std::uintptr_t, std::uintptr_t>;

struct ClockStep {
    std::uint32_t before;
    std::uint32_t after;
};

struct Digits {
    std::uint32_t seconds;
    std::uint32_t clip_frame;
};

safetyhook::InlineHook g_clock_sample_hook;
std::array<safetyhook::MidHook, elapsed_updates.size()> g_elapsed_update_hooks;
safetyhook::InlineHook g_timer_update_hook;
safetyhook::MidHook g_wrap_check_hook;
safetyhook::MidHook g_remaining_read_hook;
std::map<std::uintptr_t, ClockStep> g_clock_steps;
std::map<std::uintptr_t, Digits> g_last_digits;
std::set<Reader> g_readers_before_step;
std::uint64_t g_frame_start_update = 0;
std::uint32_t g_held_remaining = 0;

bool frame_start_now()
{
    return machine_handover::frame_start(frame_loop::updates());
}

void __cdecl hooked_clock_sample()
{
    if (frame_start_now()) {
        g_clock_sample_hook.ccall<void>();
    }
}

template <std::size_t Index> void on_elapsed_update(safetyhook::Context& context)
{
    if (!frame_start_now()) {
        context.eip = game::address(elapsed_updates[Index].skipped);
    }
}

constexpr std::array<safetyhook::MidHookFn, elapsed_updates.size()> elapsed_update_handlers{
    on_elapsed_update<0>, on_elapsed_update<1>};

void begin_frame_start(std::uint64_t update)
{
    if (g_frame_start_update != update) {
        g_clock_steps.clear();
        g_last_digits.clear();
        g_readers_before_step.clear();
        g_frame_start_update = update;
    }
}

void __fastcall hooked_timer_update(std::uintptr_t timer, void*)
{
    const std::uint64_t update = frame_loop::updates();
    if (!machine_handover::frame_start(update)) {
        g_timer_update_hook.thiscall<void>(timer);
        return;
    }
    begin_frame_start(update);
    const std::uint32_t before = remaining.get(timer);
    g_timer_update_hook.thiscall<void>(timer);
    g_clock_steps[timer] = {before, remaining.get(timer)};
}

void on_wrap_check(safetyhook::Context& context)
{
    const std::uintptr_t timer = context.esi;
    if (frame_start_now()) {
        g_last_digits[timer] = {.seconds = last_seconds.get(timer), .clip_frame = last_clip_frame.get(timer)};
        return;
    }
    const auto last = g_last_digits.find(timer);
    if (last != g_last_digits.end() && g_frame_start_update + 1 == frame_loop::updates()) {
        last_seconds.set(timer, last->second.seconds);
        last_clip_frame.set(timer, last->second.clip_frame);
    }
}

std::uint32_t remaining_seen(const Reader& reader, std::uint32_t current)
{
    const auto step = g_clock_steps.find(reader.first);
    if (!g_readers_before_step.contains(reader) || step == g_clock_steps.end()
        || step->second.after >= step->second.before) {
        return current;
    }
    return current + (step->second.before - step->second.after);
}

void on_remaining_read(safetyhook::Context& context)
{
    const std::uint64_t update = frame_loop::updates();
    const Reader reader{context.eax, read<std::uintptr_t>(context.esp)};
    if (machine_handover::frame_start(update)) {
        begin_frame_start(update);
        if (!g_clock_steps.contains(reader.first)) {
            g_readers_before_step.insert(reader);
        }
        return;
    }
    if (g_frame_start_update + 1 != update) {
        return;
    }
    const std::uint32_t current = remaining.get(reader.first);
    const std::uint32_t seen = remaining_seen(reader, current);
    if (seen != current) {
        g_held_remaining = seen;
        context.eax = address_of(&g_held_remaining) - remaining.offset;
    }
}

}

bool install()
{
    if (!game::matches(clock_sample) || !game::matches(timer_update) || !game::matches(wrap_check)
        || !game::matches(remaining_read) || !std::ranges::all_of(elapsed_updates, [](const ElapsedUpdate& entry) {
               return game::matches(entry.site);
           })) {
        return false;
    }
    g_clock_sample_hook = game::inline_hook_at(clock_sample, &hooked_clock_sample);
    g_timer_update_hook = game::inline_hook_at(timer_update, &hooked_timer_update);
    g_wrap_check_hook = game::mid_hook_at(wrap_check, on_wrap_check);
    g_remaining_read_hook = game::mid_hook_at(remaining_read, on_remaining_read);
    bool installed = g_clock_sample_hook && g_timer_update_hook && g_wrap_check_hook && g_remaining_read_hook;
    for (std::size_t index = 0; index < elapsed_updates.size(); ++index) {
        g_elapsed_update_hooks[index] = game::mid_hook_at(elapsed_updates[index].site, elapsed_update_handlers[index]);
        installed = installed && g_elapsed_update_hooks[index];
    }
    return installed;
}

}
