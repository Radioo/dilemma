#include "games/booth/sort_dial_rate.h"

#include "core/memory.h"
#include "core/sort_dial.h"
#include "features/machine_handover.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>

namespace dilemma::booth::sort_dial_rate {

namespace {

constexpr CodeSite pad_update{0x45230, {0x56, 0x6A, 0x00, 0x8B, 0xF1}};
constexpr CodeSite state_dispatch{0x43CDE, {0x8B, 0x47, 0x34, 0xBB, 0x01}};
constexpr CodeSite dial_turns{0x43DA6, {0xF6, 0x87, 0xBC, 0x00, 0x00}};
constexpr std::uintptr_t drawing = 0x4410C;

namespace cSortArc {
constexpr Field<std::int32_t> position{0x48};
constexpr Field<std::int32_t> last_step{0x78};
constexpr Field<std::int32_t> remainder{0x7C};
}

struct DrawnHalfWay {
    std::uintptr_t arc;
    std::int32_t position;
};

safetyhook::InlineHook g_pad_update_hook;
safetyhook::MidHook g_state_dispatch_hook;
safetyhook::MidHook g_dial_turns_hook;
std::optional<DrawnHalfWay> g_drawn_half_way;

bool frame_start()
{
    return machine_handover::frame_start(frame_loop::updates());
}

void __fastcall hooked_pad_update(std::uintptr_t pad, void*)
{
    if (frame_start()) {
        g_pad_update_hook.thiscall<void>(pad);
    }
}

void on_state_dispatch(safetyhook::Context& ctx)
{
    if (!g_drawn_half_way) {
        return;
    }
    if (g_drawn_half_way->arc == ctx.edi) {
        cSortArc::position.set(ctx.edi, g_drawn_half_way->position);
    }
    g_drawn_half_way.reset();
}

void on_dial_turns(safetyhook::Context& ctx)
{
    if (frame_start()) {
        return;
    }
    const std::uintptr_t arc = ctx.edi;
    const std::int32_t position = cSortArc::position.get(arc);
    g_drawn_half_way = {.arc = arc, .position = position};
    cSortArc::position.set(arc,
        sort_dial::half_way_position({.position = position,
            .remainder = cSortArc::remainder.get(arc),
            .last_step = cSortArc::last_step.get(arc)}));
    ctx.eip = game::address(drawing);
}

}

bool install()
{
    if (!game::matches(pad_update) || !game::matches(state_dispatch) || !game::matches(dial_turns)) {
        return false;
    }
    g_pad_update_hook = game::inline_hook_at(pad_update, &hooked_pad_update);
    g_state_dispatch_hook = game::mid_hook_at(state_dispatch, on_state_dispatch);
    g_dial_turns_hook = game::mid_hook_at(dial_turns, on_dial_turns);
    return g_pad_update_hook && g_state_dispatch_hook && g_dial_turns_hook;
}

}
