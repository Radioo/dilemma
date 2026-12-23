#include "games/gravity_wars/second_song_update.h"

#include "core/temporarily.h"
#include "games/gravity_wars/chart_effects.h"
#include "games/gravity_wars/early_presses.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/lane_halfway.h"
#include "games/gravity_wars/lane_places.h"
#include "games/gravity_wars/second_poll.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::second_song_update {

namespace {

namespace play = song_layout::play;
namespace work = song_layout::work;

struct Skip {
    CodeSite from;
    std::uintptr_t to;
};

constexpr PerEdition<Skip> frame_start_steps{
    .gravity_wars{{0x119EA2, {0xFF, 0x85, 0x8C, 0x01, 0x00}}, 0x11A13C},
    .heavenly_haven{{0x1285E2, {0xFF, 0x85, 0xA4, 0x01, 0x00}}, 0x128894},
};
constexpr PerEdition<Skip> chart_events{
    .gravity_wars{{0x11A1EF, {0xE8, 0x6C, 0x94, 0x00, 0x00}}, 0x11A31F},
    .heavenly_haven{{0x128947, {0xE8, 0x24, 0xDF, 0x00, 0x00}}, 0x128A6C},
};
constexpr PerEdition<Skip> scroll_speed{
    .gravity_wars{{0x11A325, {0x8B, 0x45, 0x0C, 0x85, 0xC0}}, 0x11A3F7},
    .heavenly_haven{{0x128A72, {0x8B, 0x45, 0x0C, 0x85, 0xC0}}, 0x128B44},
};
constexpr PerEdition<std::uintptr_t> lane_layers{.gravity_wars = 0x11A451, .heavenly_haven = 0x128B9E};
constexpr PerEdition<Skip> hud_values{
    .gravity_wars{{0x11A5BC, {0x8B, 0x55, 0x04, 0x8B, 0x42}}, 0x11A6CB},
    .heavenly_haven{{0x128D1E, {0x8B, 0x45, 0x04, 0x8B, 0x40}}, 0x128E1E},
};
constexpr PerEdition<Skip> hud_update{
    .gravity_wars{{0x11A701, {0xB8, 0x88, 0xB4, 0x29, 0x10}}, 0x11AE42},
    .heavenly_haven{{0x128E54, {0xB8, 0x28, 0x79, 0x30, 0x10}}, 0x129591},
};
constexpr PerEdition<CodeSite> place_hud{
    .gravity_wars{0x22420, {0x83, 0xEC, 0x08, 0x53, 0x55}},
    .heavenly_haven{0x22810, {0x83, 0xEC, 0x08, 0x53, 0x55}},
};
constexpr PerEdition<CodeSite> play_deleted{
    .gravity_wars{0x119C00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}},
    .heavenly_haven{0x128320, {0x56, 0x8B, 0xF1, 0xE8, 0x18}},
};
constexpr PerEdition<game::Function<char(__thiscall*)(std::uintptr_t)>> update_play{
    .gravity_wars{0x119E90},
    .heavenly_haven{0x1285D0},
};
constexpr std::uintptr_t notes_place_themselves = 0;
constexpr PerEdition<std::uintptr_t> place_notes{
    .gravity_wars = notes_place_themselves,
    .heavenly_haven = 0x11AA20,
};
constexpr PerEdition<game::Global<double>> scroll_fraction{.gravity_wars{0x8143D28}, .heavenly_haven{0x81CCE38}};
constexpr PerEdition<game::Global<std::uint32_t>> last_sequence_event{
    .gravity_wars{0xC3EE794},
    .heavenly_haven{0x8839DB0},
};
constexpr double half_tick = 0.5;
constexpr float half_step = 0.5F;
constexpr std::int32_t no_judgement = -1;

std::uintptr_t g_play = 0;
bool g_running = false;
bool g_shown = false;
bool g_buttons_changed = false;

void on_update_start(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(frame_start_steps->to);
    } else {
        g_play = ctx.ebp;
    }
}

void on_chart_events(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(chart_events->to);
    }
}

void on_scroll_speed(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(g_buttons_changed ? scroll_speed->to : *lane_layers);
    }
}

void on_hud_values(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(hud_values->to);
    }
}

void on_hud_update(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.esi = last_sequence_event->get();
        ctx.eip = game::address(hud_update->to);
    }
}

void on_play_deleted(safetyhook::Context& ctx)
{
    if (ctx.ecx == g_play) {
        g_play = 0;
        g_shown = false;
    }
}

constexpr PerEdition<CodeSite> start_of(const PerEdition<Skip>& skip)
{
    return {.gravity_wars = skip.gravity_wars.from, .heavenly_haven = skip.heavenly_haven.from};
}

constexpr std::array hooks{
    EditionHook{start_of(frame_start_steps), on_update_start},
    EditionHook{start_of(chart_events), on_chart_events},
    EditionHook{start_of(scroll_speed), on_scroll_speed},
    EditionHook{start_of(hud_values), on_hud_values},
    EditionHook{start_of(hud_update), on_hud_update},
    EditionHook{play_deleted, on_play_deleted},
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
        update_play->get()(song_play);
        return;
    }
    const float step = background::scroll_step.get(scenery) * background::scroll_rate.get(scenery);
    const Temporarily scroll{background::scroll, scenery, background::scroll.get(scenery) - step * half_step};
    update_play->get()(song_play);
}

void update_halfway(std::uintptr_t song_play, std::uintptr_t song)
{
    const Temporarily previous_tick{work::previous_tick, song, work::tick.get(song)};
    const Temporarily chain_tick{*song_layout::notes::chain_tick, play::notes.get(song_play), std::uint8_t{0}};
    const double frame_start_fraction = scroll_fraction->get();
    scroll_fraction->set(frame_start_fraction + half_tick);
    if (*place_notes != notes_place_themselves) {
        register_calls::st0_of_esi_call(game::address(*place_notes), play::notes.get(song_play));
    }
    chart_effects::show_halfway(song_play);
    lane_halfway::begin(song_play);
    g_running = true;
    update_background_halfway(song_play);
    g_running = false;
    lane_halfway::end();
    scroll_fraction->set(frame_start_fraction);
}

}

bool install(HMODULE libafp)
{
    return edition_hooks::match(hooks) && game::matches(*place_hud) && lane_halfway::install(libafp)
        && chart_effects::install() && early_presses::install() && lane_places::install()
        && edition_hooks::install(hooks, g_hooks);
}

void start_frame()
{
    if (g_shown) {
        second_poll::undo_before_next_poll();
        lane_halfway::undo_before_next_frame();
        chart_effects::undo_before_next_frame();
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
    register_calls::eax_of_eax_call(game::address(place_hud->rva), play::hud.get(g_play));
    early_presses::judge_as_this_tick();
    if (work::judgement.get(song) == no_judgement) {
        work::judgement.set(song, judgement);
        work::judged_kind.set(song, judged_kind);
    }
    g_shown = true;
    return true;
}

}
