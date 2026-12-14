#include "games/infinite_infection/stage_loading.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>

namespace dilemma::infinite_infection::stage_loading {

namespace {

constexpr PointerSite update_slot{0x143018, 0x4FB80};
constexpr CodeSite status_getter{0x50040, {0x8B, 0x40, 0x4C, 0xC3, 0xCC}};
constexpr Field<std::int32_t> status{0x4C};

using Update = void(__thiscall*)(std::uintptr_t loading);

struct StatusChange {
    std::uintptr_t loading;
    std::int32_t from;
    std::uint64_t update;
};

Update g_update = nullptr;
safetyhook::InlineHook g_status_getter_hook;
std::optional<StatusChange> g_change;

void __fastcall hooked_update(std::uintptr_t loading, void*)
{
    const std::int32_t before = status.get(loading);
    g_update(loading);
    if (status.get(loading) != before) {
        g_change = StatusChange{loading, before, frame_loop::updates()};
    }
}

std::int32_t __cdecl status_seen_by_other_tasks(std::uintptr_t loading)
{
    if (g_change && g_change->loading == loading
        && machine_handover::later_in_same_frame(g_change->update, frame_loop::updates())) {
        return g_change->from;
    }
    return status.get(loading);
}

__declspec(naked) void status_getter_thunk()
{
    __asm {
        push ecx
        push edx
        push eax
        call status_seen_by_other_tasks
        add esp, 4
        pop edx
        pop ecx
        ret
    }
}

}

bool install()
{
    if (!game::matches(update_slot) || !game::matches(status_getter)) {
        return false;
    }
    g_update = function_at<Update>(game::address(update_slot.target_rva));
    g_status_getter_hook = game::inline_hook_at(status_getter, &status_getter_thunk);
    return g_status_getter_hook && game::replace_pointer(update_slot, &hooked_update);
}

}
