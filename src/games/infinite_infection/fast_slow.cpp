#include "games/infinite_infection/fast_slow.h"

#include "features/fast_slow_indicator.h"
#include "features/near_timing.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/result_rows.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::fast_slow {

namespace {

constexpr CodeSite song_counters_reset{0x89840, {0x53, 0x55, 0x56, 0x57, 0x8B}};
constexpr CodeSite near_judged{0x89D30, {0x80, 0xB8, 0x50, 0x01, 0x00}};
constexpr CodeSite result_counts_shown{0x9D48D, {0xE8, 0xAE, 0x09, 0x00, 0x00}};

constexpr fast_slow_indicator::Placement song_placement{
    .anchor_clip = "usr_speed_0",
    .centre_x = 360.0F,
    .text_top = 698.0F,
    .letter_pitch = 12.0F,
    .letter_top = 0.0F,
};

safetyhook::InlineHook g_reset_hook;
safetyhook::MidHook g_near_hook;
safetyhook::MidHook g_result_hook;

int __fastcall hooked_song_counters_reset(std::uintptr_t work, void*, std::uintptr_t start)
{
    near_timing::reset();
    return g_reset_hook.thiscall<int>(work, start);
}

void on_near_judged(safetyhook::Context& ctx)
{
    if (layout::cGameSceneWork::judgements_closed.get(ctx.eax) != 0) {
        return;
    }
    near_timing::record(static_cast<std::int32_t>(ctx.ecx));
}

void on_result_counts_shown(safetyhook::Context& ctx)
{
    const std::uintptr_t panel = layout::result_display::counts_panel.get(ctx.esi);
    if (panel == 0) {
        return;
    }
    if (near_timing::total() != layout::globals::result_near_count.get()) {
        result_rows::restore(panel);
        return;
    }
    result_rows::update(panel);
}

}

void show_latest_near(std::uintptr_t hud)
{
    const std::uintptr_t panel = layout::game_hud::song_panel.get(hud);
    if (panel == 0) {
        return;
    }
    fast_slow_indicator::update(layout::BM2DLayer::afp_layer.get(panel), song_placement);
}

bool install(HMODULE afputils)
{
    if (!result_rows::install(afputils) || !game::matches(song_counters_reset) || !game::matches(near_judged)
        || !game::matches(result_counts_shown)) {
        return false;
    }
    g_reset_hook = game::inline_hook_at(song_counters_reset, &hooked_song_counters_reset);
    g_near_hook = game::mid_hook_at(near_judged, on_near_judged);
    g_result_hook = game::mid_hook_at(result_counts_shown, on_result_counts_shown);
    return true;
}

}
