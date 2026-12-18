#include "games/infinite_infection/lobby_jump.h"

#include "core/lobby_songs.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace dilemma::infinite_infection::lobby_jump {

namespace {

constexpr CodeSite selecting_knob_ticks{0xA57B8, {0x83, 0xC4, 0x0C, 0x8B, 0xF8}};
constexpr CodeSite selecting_tab_step{0xA59B8, {0x8B, 0xC1, 0xE8, 0x31, 0x51}};
constexpr CodeSite selecting_tab_stepped{0xA59BF, {0x84, 0xC0, 0x0F, 0x84, 0x58}};
constexpr CodeSite selecting_cursor_step{0xA587C, {0x8B, 0x54, 0x24, 0x18, 0x8B}};
constexpr CodeSite selecting_cursor_stepped{0xA58AA, {0x8B, 0x85, 0xD8, 0x00, 0x00}};
constexpr std::uintptr_t button_pressed_rva = 0x1FF40;
constexpr std::uintptr_t genre_tab_kind_rva = 0x4AB50;
constexpr std::uintptr_t music_table_rva = 0xC2830;
constexpr std::uintptr_t music_record_rva = 0xC2E80;
constexpr std::uintptr_t difficulty_playable_rva = 0xAB820;
constexpr std::uintptr_t sort_label_rva = 0xA3B40;
constexpr std::uintptr_t default_sound_settings_rva = 0x25B0;
constexpr std::uintptr_t snd_play_rva = 0xD4050;
constexpr game::Global<std::uintptr_t> matching_target_list{0x51B2E74};

namespace cMusicSelectScene {
constexpr Field<std::uintptr_t> music_list{0xD8};
constexpr Field<std::uintptr_t> genre_tabs{0xE0};
constexpr Field<std::uintptr_t> sort_menu{0xE4};
constexpr Field<std::uintptr_t> sort_label_clip{0xEC};
}

namespace cMusicNarrowDownSelect {
constexpr Field<std::array<std::int32_t, 8>> tabs{0x74};
constexpr Field<std::int32_t> tab_count{0x94};
constexpr Field<std::int32_t> current{0x98};
}

namespace sort_menu {
constexpr Field<std::int32_t> order{0x4C};
}

namespace CMovieClip {
constexpr Field<std::uintptr_t> vtable{0x00};
constexpr Field<std::uintptr_t> set_label{0x20};
}

namespace cMusicList {
constexpr Field<std::uint32_t> wanted_song{0x8C};
constexpr Field<std::uint32_t> wanted_difficulty{0x90};
constexpr Field<std::uint32_t> player_difficulty{0x94};
constexpr Field<std::uintptr_t> entries_begin{0xA4};
constexpr Field<std::uintptr_t> entries_end{0xA8};
constexpr Field<std::int32_t> cursor{0xB0};
constexpr Field<std::int32_t> view_row{0xD4};
constexpr std::uintptr_t entry_size = 8;
constexpr std::size_t grid_columns = 3;
constexpr std::size_t grid_minimum = 10;
}

namespace music_entry {
constexpr Field<std::uint32_t> music_id{0x00};
}

namespace cMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x50};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x08};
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
constexpr int bt_d = 7;
constexpr int system_sound_bank = 3;
constexpr int wrong_pin_sound = 0x0E;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);
using DefaultSoundSettingsFn = std::uintptr_t(__cdecl*)();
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
std::optional<std::size_t> g_jump_target;
std::optional<TabSwitch> g_tab_switch;

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

bool on_blaster_tab(std::uintptr_t scene)
{
    const std::uintptr_t tabs = cMusicSelectScene::genre_tabs.get(scene);
    return register_calls::eax_of_eax_call(game::address(genre_tab_kind_rva), tabs) == blaster_tab;
}

void play_error_beep()
{
    const std::uintptr_t settings = function_at<DefaultSoundSettingsFn>(game::address(default_sound_settings_rva))();
    const register_calls::EaxEcxCall call{.eax = wrong_pin_sound, .ecx = system_sound_bank, .first = settings};
    static_cast<void>(register_calls::al_of_eax_ecx_call(game::address(snd_play_rva), call));
}

std::vector<std::uint32_t> list_songs(std::uintptr_t music_list)
{
    const std::uintptr_t begin = cMusicList::entries_begin.get(music_list);
    const std::uintptr_t end = cMusicList::entries_end.get(music_list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = begin; entry < end; entry += cMusicList::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    const std::uintptr_t table = function_at<MusicTableFn>(game::address(music_table_rva))();
    const std::uintptr_t record = register_calls::eax_of_eax_ecx_call(game::address(music_record_rva), table, song);
    PlayableDifficulties playable{};
    for (std::size_t difficulty = 0; difficulty < playable.size(); ++difficulty) {
        playable[difficulty]
            = register_calls::al_of_eax_esi_call(game::address(difficulty_playable_rva), record, difficulty) != 0;
    }
    return listed_difficulty(wanted, playable);
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list.get();
    if (targets == 0) {
        return songs;
    }
    const std::uintptr_t head = cMusicMatchingTargetList::head.get(targets);
    for (std::uintptr_t node = list_node::next.get(head); node != head; node = list_node::next.get(node)) {
        const std::uint32_t song = list_node::music_id.get(node);
        if (difficulty_in_list(song, wanted_difficulty)) {
            songs.push_back(song);
        }
    }
    return songs;
}

LobbyTarget next_lobby_target(std::uintptr_t scene)
{
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(scene);
    const std::vector<std::uint32_t> lobbies = playable_lobby_songs(cMusicList::player_difficulty.get(music_list));
    if (on_blaster_tab(scene)) {
        return next_lobby({}, std::nullopt, lobbies);
    }
    const std::vector<std::uint32_t> songs = list_songs(music_list);
    const std::int32_t cursor = cMusicList::cursor.get(music_list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    return next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt, lobbies);
}

void jump_in_list(safetyhook::Context& ctx, std::size_t position)
{
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    if (cMusicList::cursor.get(music_list) == no_cursor && position != 0) {
        cMusicList::cursor.set(music_list, 0);
    }
    game_log::write(std::format("lobbies: jump to position {}", position));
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
        = difficulty_in_list(song, cMusicList::player_difficulty.get(music_list));
    if (all_songs == offered.end() || !difficulty) {
        return false;
    }
    const auto index = static_cast<std::int32_t>(all_songs - offered.begin());
    g_tab_switch = TabSwitch{.steps = index - cMusicNarrowDownSelect::current.get(tabs),
        .song = song,
        .difficulty = static_cast<std::uint32_t>(*difficulty)};
    selecting_knob_stack::next_tab.set(ctx.esp, 1);
    game_log::write(std::format("lobbies: open the ALL tab on song {}", song));
    return true;
}

void sort_by_title_if_songs_are_hidden(std::uintptr_t scene)
{
    const std::uintptr_t menu = cMusicSelectScene::sort_menu.get(scene);
    if (sort_menu::order.get(menu) != sort_by_hit_chart) {
        return;
    }
    sort_menu::order.set(menu, sort_by_title);
    const char* label = function_at<SortLabelFn>(game::address(sort_label_rva))(sort_by_title);
    const std::uintptr_t clip = cMusicSelectScene::sort_label_clip.get(scene);
    const std::uintptr_t set_label = CMovieClip::set_label.get(CMovieClip::vtable.get(clip));
    function_at<SetLabelFn>(set_label)(clip, label, no_frame);
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    g_tab_switch.reset();
    if (ctx.eax != 0 || !lobby_button_pressed()) {
        return;
    }
    const LobbyTarget target = next_lobby_target(ctx.ebp);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        jump_in_list(ctx, in_list->position);
        return;
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    if (elsewhere == nullptr || !open_all_songs_tab(ctx, elsewhere->song)) {
        game_log::write("lobbies: no song has a lobby");
        play_error_beep();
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
    if (list_songs(music_list).size() >= cMusicList::grid_minimum) {
        const auto row = static_cast<std::size_t>(cMusicList::cursor.get(music_list)) / cMusicList::grid_columns;
        cMusicList::view_row.set(music_list, static_cast<std::int32_t>(row));
    }
    g_jump_target.reset();
}

}

bool install()
{
    g_knob_ticks_hook = game::mid_hook_at(selecting_knob_ticks, on_knob_ticks);
    g_cursor_step_hook = game::mid_hook_at(selecting_cursor_step, on_cursor_step);
    g_cursor_stepped_hook = game::mid_hook_at(selecting_cursor_stepped, on_cursor_stepped);
    g_tab_step_hook = game::mid_hook_at(selecting_tab_step, on_tab_step);
    g_tab_stepped_hook = game::mid_hook_at(selecting_tab_stepped, on_tab_stepped);
    return g_knob_ticks_hook && g_cursor_step_hook && g_cursor_stepped_hook && g_tab_step_hook && g_tab_stepped_hook;
}

}
