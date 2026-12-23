#include "games/vivid_wave/second_song_update.h"

#include "core/temporarily.h"
#include "games/vivid_wave/chart_effects.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/early_presses.h"
#include "games/vivid_wave/lane_halfway.h"
#include "games/vivid_wave/lane_places.h"
#include "games/vivid_wave/second_poll.h"
#include "games/vivid_wave/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::second_song_update {

namespace {

namespace play = song_layout::play;
namespace work = song_layout::work;

struct Skip {
    CodeSite from;
    std::uintptr_t to;
};

constexpr Skip frame_start_steps{{0x52EB17, {0x40, 0x38, 0xB8, 0xF0, 0x01}}, 0x52EE40};
constexpr Skip chart_events{{0x52EEF3, {0xE8, 0x78, 0x13, 0x01, 0x00}}, 0x52F05A};
constexpr Skip scroll_speed{{0x52F062, {0x48, 0x8B, 0x4B, 0x18, 0x48}}, 0x52F13D};
constexpr std::uintptr_t lane_layers = 0x52F1A5;
constexpr Skip hud_values{{0x52F345, {0x48, 0x8B, 0x43, 0x08, 0x48}}, 0x52F44A};
constexpr Skip hud_update{{0x52F489, {0x48, 0x8D, 0x0D, 0xB8, 0x1D}}, 0x52FC3C};
constexpr CodeSite place_hud{0x457A00, {0x48, 0x89, 0x5C, 0x24, 0x10}};
constexpr CodeSite play_deleted{0x52FCC0, {0x40, 0x57, 0x48, 0x83, 0xEC}};
constexpr game::Function<char (*)(std::uintptr_t)> update_play{0x52EAD0};
constexpr game::Function<void (*)(std::uintptr_t)> place_notes{0x521BC0};
constexpr game::Global<double> scroll_fraction{0x886A30};
constexpr game::Global<std::uint32_t> last_sequence_event{0xF661E0};
constexpr std::uintptr_t button_lights = 3;
constexpr std::uintptr_t key_beam_count = 5;
constexpr double half_tick = 0.5;
constexpr float half_step = 0.5F;
constexpr std::int32_t no_judgement = -1;

std::uintptr_t g_play = 0;
bool g_running = false;
bool g_shown = false;
bool g_buttons_changed = false;

void on_update_start(safetyhook::Context& ctx)
{
    if (!g_running) {
        g_play = ctx.rbx;
        return;
    }
    play::updates.set(ctx.rbx, play::updates.get(ctx.rbx) - 1);
    ctx.r13 = button_lights;
    ctx.xmm9 = {};
    ctx.rip = game::address(frame_start_steps.to);
}

void on_chart_events(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.r12 = game::base();
        ctx.rsi = key_beam_count;
        ctx.rip = game::address(chart_events.to);
    }
}

void on_scroll_speed(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.xmm8 = {};
        ctx.rip = game::address(g_buttons_changed ? scroll_speed.to : lane_layers);
    }
}

void on_hud_values(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.rip = game::address(hud_values.to);
    }
}

void on_hud_update(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.rbx = last_sequence_event.get();
        ctx.rsi = 0;
        ctx.rip = game::address(hud_update.to);
    }
}

void on_play_deleted(safetyhook::Context& ctx)
{
    if (ctx.rcx == g_play) {
        g_play = 0;
        g_shown = false;
    }
}

constexpr std::array hooks{
    CodeHook{frame_start_steps.from, on_update_start},
    CodeHook{chart_events.from, on_chart_events},
    CodeHook{scroll_speed.from, on_scroll_speed},
    CodeHook{hud_values.from, on_hud_values},
    CodeHook{hud_update.from, on_hud_update},
    CodeHook{play_deleted, on_play_deleted},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

bool song_moves(std::uintptr_t song)
{
    return work::playing.get(song) != 0 && work::tick.get(song) > 0
        && work::tick.get(song) > work::previous_tick.get(song);
}

void update_background_halfway(std::uintptr_t song_play)
{
    namespace background = song_layout::background;
    const std::uintptr_t scenery = play::background.get(song_play);
    if (scenery == 0) {
        update_play.get()(song_play);
        return;
    }
    const float step = background::scroll_step.get(scenery) * background::scroll_rate.get(scenery);
    const Temporarily scroll{background::scroll, scenery, background::scroll.get(scenery) - step * half_step};
    update_play.get()(song_play);
}

void update_halfway(std::uintptr_t song_play, std::uintptr_t song)
{
    const Temporarily previous_tick{work::previous_tick, song, work::tick.get(song)};
    const Temporarily chain_tick{song_layout::notes::chain_tick, play::notes.get(song_play), std::uint8_t{0}};
    const double frame_start_fraction = scroll_fraction.get();
    scroll_fraction.set(frame_start_fraction + half_tick);
    place_notes.get()(play::notes.get(song_play));
    chart_effects::show_halfway(song_play);
    lane_halfway::begin(song_play);
    g_running = true;
    update_background_halfway(song_play);
    g_running = false;
    lane_halfway::end();
    scroll_fraction.set(frame_start_fraction);
}

}

bool install(HMODULE afp_core)
{
    return match(hooks) && game::matches(place_hud) && chart_effects::install() && early_presses::install()
        && lane_halfway::install(afp_core) && lane_places::install() && install_all(hooks, g_hooks);
}

void start_frame()
{
    if (g_shown) {
        second_poll::undo_before_next_poll();
        chart_effects::undo_before_next_frame();
        lane_halfway::undo_before_next_frame();
    }
    g_play = 0;
    g_shown = false;
}

bool run()
{
    if (g_play == 0 || !song_moves(play::work.get(g_play))) {
        return false;
    }
    const std::uintptr_t song = play::work.get(g_play);
    const std::int32_t judgement = work::judgement.get(song);
    const std::int32_t judged_kind = work::judged_kind.get(song);
    const second_poll::Edges edges = second_poll::read_inputs(g_play);
    g_buttons_changed = (edges.pressed | edges.released) != 0;
    work::judgement.set(song, no_judgement);
    early_presses::judge_as_next_tick(edges.pressed);
    update_halfway(g_play, song);
    game::Function<void (*)(std::uintptr_t)>{place_hud.rva}.get()(play::hud.get(g_play));
    early_presses::judge_as_this_tick();
    if (work::judgement.get(song) == no_judgement) {
        work::judgement.set(song, judgement);
        work::judged_kind.set(song, judged_kind);
    }
    g_shown = true;
    return true;
}

}
