#include "games/gravity_wars/lobby_jump.h"

#include "core/lobby_songs.h"
#include "core/ring_view.h"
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

namespace dilemma::gravity_wars::lobby_jump {

namespace {

constexpr CodeSite selecting_knob_ticks{0x13D61C, {0x8B, 0xD8, 0xE8, 0x3D, 0xE0}};
constexpr CodeSite selecting_cursor_step{0x13D6F9, {0x8B, 0x54, 0x24, 0x18, 0x52}};
constexpr CodeSite selecting_cursor_stepped{0x13D705, {0x84, 0xC0, 0x0F, 0x84, 0x47}};
constexpr CodeSite folder_menu_start_test{0x13DD90, {0x84, 0xC0, 0x0F, 0x85, 0x82}};
constexpr std::uintptr_t folder_menu_rebuild_rva = 0x13DDD5;
constexpr std::uintptr_t folder_menu_close_rva = 0x13DE1A;
constexpr std::uintptr_t button_pressed_rva = 0x41A20;
constexpr std::uintptr_t current_folder_rva = 0xA30A0;
constexpr std::uintptr_t folder_kind_rva = 0x159530;
constexpr std::uintptr_t music_table_rva = 0x17E710;
constexpr std::uintptr_t music_record_rva = 0x1893F0;
constexpr std::uintptr_t difficulty_playable_rva = 0x158AA0;
constexpr std::uintptr_t sort_label_rva = 0x13B520;
constexpr std::uintptr_t sound_settings_rva = 0x2B00;
constexpr std::uintptr_t sound_play_rva = 0x1B0AC0;
constexpr game::Global<std::uintptr_t> matching_target_list{0x8143C2C};

namespace CMusicSelectScene {
constexpr Field<std::uintptr_t> music_list{0xDC};
constexpr Field<std::uintptr_t> folders{0xE4};
constexpr Field<std::uintptr_t> sort_select{0xE8};
constexpr Field<std::uintptr_t> sort_label_clip{0xF0};
}

namespace folder_list {
constexpr Field<std::int32_t> current{0x74};
constexpr Field<std::array<std::int32_t, 32>> ids{0x78};
constexpr Field<std::int32_t> count{0xF8};
}

namespace sort_select {
constexpr Field<std::int32_t> order{0x4C};
constexpr Field<std::int32_t> highlighted{0x50};
}

namespace CMovieClip {
constexpr Field<std::uintptr_t> vtable{0x00};
constexpr Field<std::uintptr_t> set_label{0x20};
}

namespace music_list {
constexpr Field<std::uint32_t> wanted_song{0x8C};
constexpr Field<std::uint32_t> wanted_difficulty{0x90};
constexpr Field<std::uint32_t> player_difficulty{0x94};
constexpr Field<std::uintptr_t> entries_begin{0xA4};
constexpr Field<std::uintptr_t> entries_end{0xA8};
constexpr Field<std::int32_t> cursor{0xB0};
constexpr Field<std::int32_t> view_row{0xD8};
constexpr Field<std::int32_t> rows{0xE4};
constexpr std::uintptr_t entry_size = 8;
constexpr std::size_t grid_columns = 3;
constexpr std::size_t grid_minimum = 10;
constexpr std::size_t shown_rows = 3;
}

namespace music_entry {
constexpr Field<std::uint32_t> music_id{0x00};
}

namespace CMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x50};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x08};
}

namespace selecting_stack {
constexpr Field<std::uint8_t> fx_l_tapped{0x16};
constexpr Field<std::uint8_t> fx_held{0x18};
}

constexpr std::uintptr_t blaster_kind = 4;
constexpr std::int32_t all_songs_folder = 0;
constexpr std::int32_t sort_by_title = 0;
constexpr std::int32_t sort_by_hit_chart = 3;
constexpr std::int32_t no_cursor = -1;
constexpr int no_frame = -1;
constexpr int bt_d = 7;
constexpr std::uintptr_t system_sound_bank = 3;
constexpr std::uintptr_t nothing_to_do_sound = 0x5A;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);
using GameObjectFn = std::uintptr_t(__cdecl*)();
using SortLabelFn = const char*(__fastcall*)(std::int32_t order);
using SetLabelFn = int(__thiscall*)(std::uintptr_t clip, const char* label, int frame);

struct FolderSwitch {
    std::int32_t steps = 0;
    std::uint32_t song = 0;
    std::uint32_t difficulty = 0;
    bool stepped = false;
};

safetyhook::MidHook g_knob_ticks_hook;
safetyhook::MidHook g_cursor_step_hook;
safetyhook::MidHook g_cursor_stepped_hook;
safetyhook::MidHook g_folder_menu_hook;
std::optional<std::size_t> g_jump_target;
std::optional<FolderSwitch> g_folder_switch;

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

bool on_blaster_folder(std::uintptr_t scene)
{
    const std::uintptr_t folders = CMusicSelectScene::folders.get(scene);
    const auto folder
        = static_cast<std::uintptr_t>(register_calls::eax_of_esi_call(game::address(current_folder_rva), folders));
    return register_calls::eax_of_eax_ecx_call(game::address(folder_kind_rva), 0, folder) == blaster_kind;
}

void play_error_sound()
{
    const std::uintptr_t settings = function_at<GameObjectFn>(game::address(sound_settings_rva))();
    const register_calls::RecordedCall call{
        .eax = system_sound_bank, .first = settings, .second = nothing_to_do_sound, .third = 0};
    register_calls::eax_of_recorded_call(game::address(sound_play_rva), call);
}

std::vector<std::uint32_t> list_songs(std::uintptr_t list)
{
    const std::uintptr_t begin = music_list::entries_begin.get(list);
    const std::uintptr_t end = music_list::entries_end.get(list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = begin; entry < end; entry += music_list::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    const std::uintptr_t table = function_at<GameObjectFn>(game::address(music_table_rva))();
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
    const std::uintptr_t head = CMusicMatchingTargetList::head.get(targets);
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
    const std::uintptr_t list = CMusicSelectScene::music_list.get(scene);
    const std::vector<std::uint32_t> lobbies = playable_lobby_songs(music_list::player_difficulty.get(list));
    if (on_blaster_folder(scene)) {
        return next_lobby({}, std::nullopt, lobbies);
    }
    const std::vector<std::uint32_t> songs = list_songs(list);
    const std::int32_t cursor = music_list::cursor.get(list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    return next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt, lobbies);
}

void jump_in_list(safetyhook::Context& ctx, std::size_t position)
{
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.ebp);
    if (music_list::cursor.get(list) == no_cursor && position != 0) {
        music_list::cursor.set(list, 0);
    }
    game_log::write(std::format("lobbies: jump to position {}", position));
    g_jump_target = position;
    ctx.eax = static_cast<std::uintptr_t>(static_cast<std::int32_t>(position) - music_list::cursor.get(list));
}

std::optional<std::int32_t> all_songs_index(std::uintptr_t folders)
{
    const auto ids = folder_list::ids.get(folders);
    const auto count = static_cast<std::size_t>(std::max(folder_list::count.get(folders), 0));
    const auto offered = std::span{ids}.first(std::min(count, ids.size()));
    const auto all_songs = std::ranges::find(offered, all_songs_folder);
    if (all_songs == offered.end()) {
        return std::nullopt;
    }
    return static_cast<std::int32_t>(all_songs - offered.begin());
}

bool open_all_songs_folder(safetyhook::Context& ctx, std::uint32_t song)
{
    const std::uintptr_t folders = CMusicSelectScene::folders.get(ctx.ebp);
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.ebp);
    const std::optional<std::int32_t> index = all_songs_index(folders);
    const std::optional<std::size_t> difficulty = difficulty_in_list(song, music_list::player_difficulty.get(list));
    if (!index || !difficulty) {
        return false;
    }
    const std::int32_t steps = *index - folder_list::current.get(folders);
    const std::uintptr_t sorts = CMusicSelectScene::sort_select.get(ctx.ebp);
    if (steps == 0 && sort_select::order.get(sorts) != sort_by_hit_chart) {
        return false;
    }
    g_folder_switch = FolderSwitch{.steps = steps, .song = song, .difficulty = static_cast<std::uint32_t>(*difficulty)};
    selecting_stack::fx_l_tapped.set(ctx.esp, 1);
    ctx.eax = 0;
    ctx.edi = 0;
    game_log::write(std::format("lobbies: open the ALL folder on song {}", song));
    return true;
}

void sort_by_title_if_songs_are_hidden(std::uintptr_t scene)
{
    const std::uintptr_t sorts = CMusicSelectScene::sort_select.get(scene);
    if (sort_select::order.get(sorts) != sort_by_hit_chart) {
        return;
    }
    sort_select::order.set(sorts, sort_by_title);
    sort_select::highlighted.set(sorts, sort_by_title);
    const char* label = function_at<SortLabelFn>(game::address(sort_label_rva))(sort_by_title);
    const std::uintptr_t clip = CMusicSelectScene::sort_label_clip.get(scene);
    const std::uintptr_t set_label = CMovieClip::set_label.get(CMovieClip::vtable.get(clip));
    function_at<SetLabelFn>(set_label)(clip, label, no_frame);
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    g_folder_switch.reset();
    if (ctx.eax != 0 || !lobby_button_pressed()) {
        return;
    }
    const LobbyTarget target = next_lobby_target(ctx.ebp);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        jump_in_list(ctx, in_list->position);
        return;
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    if (elsewhere == nullptr || !open_all_songs_folder(ctx, elsewhere->song)) {
        game_log::write("lobbies: no song has a lobby");
        play_error_sound();
    }
}

void on_folder_menu_start_test(safetyhook::Context& ctx)
{
    if (!g_folder_switch) {
        return;
    }
    if (g_folder_switch->stepped) {
        ctx.eip = game::address(folder_menu_close_rva);
        g_folder_switch.reset();
        return;
    }
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.ebp);
    music_list::wanted_song.set(list, g_folder_switch->song);
    music_list::wanted_difficulty.set(list, g_folder_switch->difficulty);
    sort_by_title_if_songs_are_hidden(ctx.ebp);
    g_folder_switch->stepped = true;
    if (g_folder_switch->steps == 0) {
        ctx.eip = game::address(folder_menu_rebuild_rva);
        return;
    }
    ctx.eax = 0;
    ctx.esi = static_cast<std::uintptr_t>(g_folder_switch->steps);
}

void on_cursor_step(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        selecting_stack::fx_held.set(ctx.esp, 0);
    }
}

void on_cursor_stepped(safetyhook::Context& ctx)
{
    if (!g_jump_target) {
        return;
    }
    g_jump_target.reset();
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.ebp);
    if (static_cast<std::uint8_t>(ctx.eax) == 0 || list_songs(list).size() < music_list::grid_minimum) {
        return;
    }
    const auto row = static_cast<std::size_t>(music_list::cursor.get(list)) / music_list::grid_columns;
    const auto view = static_cast<std::size_t>(music_list::view_row.get(list));
    const auto rows = static_cast<std::size_t>(music_list::rows.get(list));
    music_list::view_row.set(list, static_cast<std::int32_t>(view_showing(row, view, rows, music_list::shown_rows)));
}

}

bool install()
{
    g_knob_ticks_hook = game::mid_hook_at(selecting_knob_ticks, on_knob_ticks);
    g_cursor_step_hook = game::mid_hook_at(selecting_cursor_step, on_cursor_step);
    g_cursor_stepped_hook = game::mid_hook_at(selecting_cursor_stepped, on_cursor_stepped);
    g_folder_menu_hook = game::mid_hook_at(folder_menu_start_test, on_folder_menu_start_test);
    return g_knob_ticks_hook && g_cursor_step_hook && g_cursor_stepped_hook && g_folder_menu_hook;
}

}
