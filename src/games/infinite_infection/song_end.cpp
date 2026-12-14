#include "games/infinite_infection/song_end.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::infinite_infection::song_end {

namespace {

constexpr CodeSite step_call{0x8D7C4, {0xE8, 0x07, 0x00, 0xF8, 0xFF}};
constexpr game::Function<int(__stdcall*)(std::uintptr_t)> step{0xD7D0};
constexpr Field<std::int32_t> phase{0x268};
constexpr Field<std::int32_t> phase_updates{0xB4};
constexpr std::int32_t phase_the_scene_passes_over = 2;

constexpr std::array last_update_compares{
    game::CodePatch{{0xDA06, {0x68, 0x01, 0x00, 0x00, 0x0F}}, {0xD1, 0x02, 0x00, 0x00, 0x0F}},
    game::CodePatch{{0xDB4A, {0x14, 0x0F, 0x8E, 0xA2, 0x00}}, {0x29, 0x0F, 0x8E, 0xA2, 0x00}},
};

struct DrawnPhase {
    std::int32_t phase;
    std::int32_t last_update;
};

constexpr std::array drawn_phases{DrawnPhase{3, 721}, DrawnPhase{4, 41}};

struct PhaseSwitch {
    std::int32_t from;
    std::uint64_t update;
};

std::optional<PhaseSwitch> g_switch;

std::optional<std::int32_t> last_update_of(std::int32_t drawn)
{
    for (const DrawnPhase& entry : drawn_phases) {
        if (entry.phase == drawn) {
            return entry.last_update;
        }
    }
    return std::nullopt;
}

int draw_phase_switched_from(std::uintptr_t hud, std::int32_t from)
{
    const std::optional<std::int32_t> last_update = last_update_of(from);
    if (last_update) {
        const std::int32_t now = phase.get(hud);
        const std::int32_t updates = phase_updates.get(hud);
        phase.set(hud, from);
        phase_updates.set(hud, *last_update);
        step.get()(hud);
        phase.set(hud, now);
        phase_updates.set(hud, updates);
    }
    return phase_the_scene_passes_over;
}

int __stdcall step_switching_at_frame_starts(std::uintptr_t hud)
{
    const std::uint64_t update = frame_loop::updates();
    if (g_switch && machine_handover::later_in_same_frame(g_switch->update, update)) {
        return draw_phase_switched_from(hud, g_switch->from);
    }
    const std::int32_t before = phase.get(hud);
    const int result = step.get()(hud);
    if (phase.get(hud) != before) {
        g_switch = PhaseSwitch{before, update};
    }
    return result;
}

}

bool install()
{
    if (!game::matches(step_call)) {
        return false;
    }
    for (const game::CodePatch& patch : last_update_compares) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    game::patch_all(last_update_compares);
    return game::redirect_call(step_call, &step_switching_at_frame_starts);
}

}
