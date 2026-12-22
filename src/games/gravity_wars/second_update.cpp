#include "games/gravity_wars/second_update.h"

#include "features/afp_frame_writes.h"
#include "features/drawn_counters.h"
#include "features/freed_blocks.h"
#include "features/placing_steps.h"
#include "games/gravity_wars/appeal_card_fades.h"
#include "games/gravity_wars/clip_followers.h"
#include "games/gravity_wars/clip_placing_steps.h"
#include "games/gravity_wars/clip_tints.h"
#include "games/gravity_wars/counting_draws.h"
#include "games/gravity_wars/draw_queues.h"
#include "games/gravity_wars/drawn_once.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/halfway_placements.h"
#include "games/gravity_wars/information_rows.h"
#include "games/gravity_wars/map_pages.h"
#include "games/gravity_wars/map_picture.h"
#include "games/gravity_wars/menu_motion.h"
#include "games/gravity_wars/menu_replay_holds.h"
#include "games/gravity_wars/screen_changes.h"
#include "games/gravity_wars/second_song_update.h"
#include "games/gravity_wars/song_monitor.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::second_update {

namespace {

constexpr PerEdition<freed_blocks::Layout> crt_free{
    .gravity_wars{{0x2197D5, {0x6A, 0x0C, 0x68, 0xC0, 0x61}}, {0x21E93F, {0x6A, 0x10, 0x68, 0x00, 0x66}}},
    .heavenly_haven{{0x276BA1, {0x6A, 0x0C, 0x68, 0x48, 0xF8}}, {0x27BC9E, {0x6A, 0x10, 0x68, 0x28, 0xFC}}},
};

void forget_freed(std::uintptr_t block, std::size_t size)
{
    menu_motion::forget_freed(block, size);
    halfway_placements::forget_freed(block, size);
    map_pages::forget_freed(block, size);
    clip_followers::forget_freed(block, size);
    placing_steps::forget_freed(block, size);
    song_monitor::forget_freed(block, size);
    drawn_once::forget_freed(block, size);
    drawn_counters::forget_freed(block, size);
}

bool g_installed = false;
bool g_draws_again = false;

}

bool install(HMODULE libafp)
{
    g_installed = draw_queues::install() && second_song_update::install(libafp) && menu_motion::install()
        && menu_replay_holds::install() && halfway_placements::install() && map_pages::install()
        && map_picture::install() && freed_blocks::install(*crt_free, &forget_freed) && clip_followers::install(libafp)
        && clip_placing_steps::install() && information_rows::install(libafp) && song_monitor::install()
        && drawn_once::install() && appeal_card_fades::install() && counting_draws::install() && clip_tints::install()
        && afp_frame_writes::install(libafp);
    return g_installed;
}

void start_frame()
{
    if (g_installed) {
        second_song_update::start_frame();
        menu_motion::start_frame();
        halfway_placements::start_frame();
        map_pages::start_frame();
        map_picture::start_frame();
        clip_followers::start_frame();
        placing_steps::start_frame();
        information_rows::start_frame();
        song_monitor::start_frame();
        drawn_once::start_frame();
        appeal_card_fades::start_frame();
        drawn_counters::start_frame();
        afp_frame_writes::start_frame();
    }
}

void frame_moved(std::uintptr_t)
{
    if (g_installed) {
        clip_followers::frame_moved();
        draw_queues::mark_before_draws();
        afp_frame_writes::start_drawing();
    }
}

void frame_displayed(std::uintptr_t screens)
{
    draw_queues::frame_displayed();
    g_draws_again = g_installed && !screen_changes::waiting(screens);
    if (g_draws_again) {
        placing_steps::frame_displayed();
    } else if (g_installed) {
        draw_queues::clear_text();
    }
}

bool keeps_frame_on_screen()
{
    return g_installed && !g_draws_again;
}

GameWork move()
{
    const bool song_moved = g_installed && second_song_update::run();
    if (g_draws_again) {
        if (!song_moved) {
            drawn_once::give_lane_back();
        }
        afp_frame_writes::start_borrowing();
        draw_queues::rewind_to_mark();
        information_rows::show_between_frames();
        menu_motion::show_half_a_frame_ahead();
        halfway_placements::show_half_a_frame_ahead();
        map_pages::show_half_a_frame_ahead();
        clip_followers::show_half_a_frame_ahead();
        placing_steps::show_half_a_frame_ahead();
        map_pages::draw_labels_again();
        song_monitor::show_half_a_frame_ahead();
        appeal_card_fades::show_half_a_frame_ahead();
        drawn_counters::draw_again();
        drawn_once::give_quads_back();
        map_picture::redraw_half_a_frame_ahead();
    }
    return GameWork::waits_for_next_frame;
}

GameWork draw()
{
    return g_draws_again ? GameWork::runs : GameWork::waits_for_next_frame;
}

GameWork after_display()
{
    if (g_draws_again) {
        menu_motion::show_frame_again();
        halfway_placements::show_frame_again();
        map_pages::show_frame_again();
        draw_queues::clear_text();
        map_picture::restore_frame();
        clip_followers::show_frame_again();
        placing_steps::show_frame_again();
        song_monitor::show_frame_again();
        drawn_once::show_frame_again();
        drawn_counters::show_frame_again();
        afp_frame_writes::put_back();
    }
    return GameWork::waits_for_next_frame;
}

}
