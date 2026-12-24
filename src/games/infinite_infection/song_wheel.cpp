#include "games/infinite_infection/song_wheel.h"

#include "features/system_sound.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/music_select.h"
#include "games/infinite_infection/scene_ids.h"
#include "games/infinite_infection/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <utility>

namespace dilemma::infinite_infection::song_wheel {

namespace {

constexpr CodeSite selecting_knob_ticks{0xA57B8, {0x83, 0xC4, 0x0C, 0x8B, 0xF8}};
constexpr CodeSite selecting_tab_step{0xA59B8, {0x8B, 0xC1, 0xE8, 0x31, 0x51}};
constexpr CodeSite selecting_tab_stepped{0xA59BF, {0x84, 0xC0, 0x0F, 0x84, 0x58}};
constexpr CodeSite selecting_cursor_step{0xA587C, {0x8B, 0x54, 0x24, 0x18, 0x8B}};
constexpr CodeSite selecting_cursor_stepped{0xA58AA, {0x8B, 0x85, 0xD8, 0x00, 0x00}};
constexpr std::uintptr_t genre_tab_kind_rva = 0x4AB50;
constexpr std::uintptr_t music_table_rva = 0xC2830;
constexpr std::uintptr_t music_record_rva = 0xC2E80;
constexpr std::uintptr_t difficulty_playable_rva = 0xAB820;
constexpr std::uintptr_t sort_label_rva = 0xA3B40;

namespace CMovieClip {
constexpr Field<std::uintptr_t> vtable{0x00};
constexpr Field<std::uintptr_t> set_label{0x20};
}

namespace selecting_knob_stack {
constexpr Field<std::uint8_t> next_tab{0x23};
}

namespace selecting_stack {
constexpr Field<std::uint32_t> page_step{0x18};
}

constexpr int blaster_tab = 1;
constexpr std::int32_t all_songs_tab = 0;
constexpr std::int32_t sort_by_title = 0;
constexpr std::int32_t sort_by_hit_chart = 3;
constexpr std::int32_t no_cursor = -1;
constexpr int no_frame = -1;
constexpr std::uint32_t song_limit = 1024;

using MusicTableFn = std::uintptr_t(__cdecl*)();
using SortLabelFn = const char*(__fastcall*)(std::int32_t order);
using SetLabelFn = int(__thiscall*)(std::uintptr_t clip, const char* label, int frame);

struct TabSwitch {
    std::int32_t steps = 0;
    std::uint32_t song = 0;
    std::uint32_t difficulty = 0;
};

safetyhook::MidHook g_knob_ticks_hook;
safetyhook::MidHook g_cursor_step_hook;
safetyhook::MidHook g_cursor_stepped_hook;
safetyhook::MidHook g_tab_step_hook;
safetyhook::MidHook g_tab_stepped_hook;
Chooser g_chooser = nullptr;
std::optional<std::uint32_t> g_song_asked;
std::optional<std::size_t> g_jump_target;
std::optional<TabSwitch> g_tab_switch;
dilemma::sub_screen::SongChoice g_choice;
bool g_choice_known = false;

bool on_blaster_tab(std::uintptr_t music_select)
{
    const std::uintptr_t tabs = cMusicSelectScene::genre_tabs.get(music_select);
    return register_calls::eax_of_eax_call(game::address(genre_tab_kind_rva), tabs) == blaster_tab;
}

void note_playable_charts()
{
    for (std::uint32_t song = 1; song < song_limit; ++song) {
        const PlayableDifficulties playable = playable_difficulties(song);
        for (std::size_t chart = 0; chart < playable.size(); ++chart) {
            g_choice.playable.at(chart).set(song, playable.at(chart));
        }
    }
    g_choice_known = true;
}

void remember_choice(std::uintptr_t music_list)
{
    if (!g_choice_known) {
        note_playable_charts();
    }
    g_choice.difficulty = cMusicList::player_difficulty.get(music_list);
}

void jump_in_list(safetyhook::Context& ctx, std::size_t position)
{
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    if (cMusicList::cursor.get(music_list) == no_cursor && position != 0) {
        cMusicList::cursor.set(music_list, 0);
    }
    game_log::write(std::format("songs: jump to position {}", position));
    g_jump_target = position;
    ctx.eax = static_cast<std::uintptr_t>(static_cast<std::int32_t>(position) - cMusicList::cursor.get(music_list));
}

bool open_all_songs_tab(safetyhook::Context& ctx, std::uint32_t song)
{
    const std::uintptr_t tabs = cMusicSelectScene::genre_tabs.get(ctx.ebp);
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    const auto ids = cMusicNarrowDownSelect::tabs.get(tabs);
    const auto count = static_cast<std::size_t>(cMusicNarrowDownSelect::tab_count.get(tabs));
    const auto offered = std::span{ids}.first(std::min(count, ids.size()));
    const auto all_songs = std::ranges::find(offered, all_songs_tab);
    const std::optional<std::size_t> difficulty
        = listed_difficulty(cMusicList::player_difficulty.get(music_list), playable_difficulties(song));
    if (all_songs == offered.end() || !difficulty) {
        return false;
    }
    const auto index = static_cast<std::int32_t>(all_songs - offered.begin());
    g_tab_switch = TabSwitch{.steps = index - cMusicNarrowDownSelect::current.get(tabs),
        .song = song,
        .difficulty = static_cast<std::uint32_t>(*difficulty)};
    selecting_knob_stack::next_tab.set(ctx.esp, 1);
    game_log::write(std::format("songs: open the ALL tab on song {}", song));
    return true;
}

void go_to_song(safetyhook::Context& ctx, std::uint32_t song)
{
    const std::vector<std::uint32_t> songs = shown_songs(ctx.ebp);
    const auto found = std::ranges::find(songs, song);
    if (found != songs.end()) {
        jump_in_list(ctx, static_cast<std::size_t>(found - songs.begin()));
        return;
    }
    if (!open_all_songs_tab(ctx, song)) {
        game_log::write(std::format("songs: song {} is not on the music select", song));
        system_sound::play(system_sounds, &system_sound::Layout::wrong_pin);
    }
}

void sort_by_title_if_songs_are_hidden(std::uintptr_t music_select)
{
    const std::uintptr_t menu = cMusicSelectScene::sort_menu.get(music_select);
    if (sort_menu::order.get(menu) != sort_by_hit_chart) {
        return;
    }
    sort_menu::order.set(menu, sort_by_title);
    const char* label = function_at<SortLabelFn>(game::address(sort_label_rva))(sort_by_title);
    const std::uintptr_t clip = cMusicSelectScene::sort_label_clip.get(music_select);
    const std::uintptr_t set_label = CMovieClip::set_label.get(CMovieClip::vtable.get(clip));
    function_at<SetLabelFn>(set_label)(clip, label, no_frame);
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    g_tab_switch.reset();
    remember_choice(cMusicSelectScene::music_list.get(ctx.ebp));
    if (ctx.eax != 0) {
        return;
    }
    std::optional<std::uint32_t> song = std::exchange(g_song_asked, std::nullopt);
    if (!song && g_chooser != nullptr) {
        song = g_chooser(ctx.ebp);
    }
    if (song) {
        go_to_song(ctx, *song);
    }
}

void on_tab_step(safetyhook::Context& ctx)
{
    if (!g_tab_switch) {
        return;
    }
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    cMusicList::wanted_song.set(music_list, g_tab_switch->song);
    cMusicList::wanted_difficulty.set(music_list, g_tab_switch->difficulty);
    sort_by_title_if_songs_are_hidden(ctx.ebp);
    ctx.ecx = static_cast<std::uintptr_t>(g_tab_switch->steps);
}

void on_tab_stepped(safetyhook::Context& ctx)
{
    if (g_tab_switch) {
        ctx.eax = 1;
        g_tab_switch.reset();
    }
}

void on_cursor_step(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        selecting_stack::page_step.set(ctx.esp, 0);
    }
}

void on_cursor_stepped(safetyhook::Context& ctx)
{
    if (!g_jump_target) {
        return;
    }
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    if (shown_songs(ctx.ebp).size() >= cMusicList::grid_minimum) {
        const auto row = static_cast<std::size_t>(cMusicList::cursor.get(music_list)) / cMusicList::grid_columns;
        cMusicList::view_row.set(music_list, static_cast<std::int32_t>(row));
    }
    g_jump_target.reset();
}

}

bool install()
{
    if (g_knob_ticks_hook) {
        return true;
    }
    g_knob_ticks_hook = game::mid_hook_at(selecting_knob_ticks, on_knob_ticks);
    g_cursor_step_hook = game::mid_hook_at(selecting_cursor_step, on_cursor_step);
    g_cursor_stepped_hook = game::mid_hook_at(selecting_cursor_stepped, on_cursor_stepped);
    g_tab_step_hook = game::mid_hook_at(selecting_tab_step, on_tab_step);
    g_tab_stepped_hook = game::mid_hook_at(selecting_tab_stepped, on_tab_stepped);
    return g_knob_ticks_hook && g_cursor_step_hook && g_cursor_stepped_hook && g_tab_step_hook && g_tab_stepped_hook;
}

void jump_when_asked_by(Chooser chooser)
{
    g_chooser = chooser;
}

void jump_to_song(std::size_t song)
{
    g_song_asked = static_cast<std::uint32_t>(song);
}

const dilemma::sub_screen::SongChoice& song_choice()
{
    if (layout::globals::scene.get() != scene_id::music_select) {
        g_choice_known = false;
        g_song_asked.reset();
    }
    return g_choice;
}

PlayableDifficulties playable_difficulties(std::uint32_t song)
{
    const std::uintptr_t table = function_at<MusicTableFn>(game::address(music_table_rva))();
    const std::uintptr_t record = register_calls::eax_of_eax_ecx_call(game::address(music_record_rva), table, song);
    PlayableDifficulties playable{};
    for (std::size_t difficulty = 0; difficulty < playable.size(); ++difficulty) {
        playable.at(difficulty)
            = register_calls::al_of_eax_esi_call(game::address(difficulty_playable_rva), record, difficulty) != 0;
    }
    return playable;
}

std::vector<std::uint32_t> shown_songs(std::uintptr_t music_select)
{
    if (on_blaster_tab(music_select)) {
        return {};
    }
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(music_select);
    const std::uintptr_t end = cMusicList::entries_end.get(music_list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = cMusicList::entries_begin.get(music_list); entry < end;
        entry += cMusicList::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

}
