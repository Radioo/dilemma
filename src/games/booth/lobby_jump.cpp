#include "games/booth/lobby_jump.h"

#include "core/lobby_songs.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <utility>

namespace dilemma::booth::lobby_jump {

namespace {

constexpr CodeSite selecting_sort_arc_result{0x46477, {0x8B, 0x44, 0x24, 0x18, 0x85}};
constexpr CodeSite apply_jump_cursor_store{0x48681, {0x8B, 0xF3, 0x89, 0x43, 0x14}};
constexpr std::uintptr_t button_pressed_rva = 0x154A0;
constexpr std::uintptr_t default_sound_settings_rva = 0x2500;
constexpr std::uintptr_t snd_play_rva = 0x78D20;

constexpr std::size_t music_select_list_capacity = 256;

namespace cMusicSelect {
constexpr Field<std::int32_t> song_count{0x0C};
constexpr Field<std::int32_t> cursor{0x14};
constexpr Field<std::array<std::uint32_t, music_select_list_capacity>> songs{0x18};
constexpr Field<std::array<std::uint8_t, music_select_list_capacity>> lobby_songs{0x434};
constexpr std::uintptr_t sort_arc = 0x5F8;
}

namespace sort_arc_fields {
constexpr Field<std::int32_t> state{0x34};
}

namespace selecting_stack {
constexpr Field<std::int32_t> sort_arc_result{0x18};
}

constexpr std::int32_t sort_arc_ready = 2;
constexpr std::int32_t sort_arc_jump_cursor = 3;
constexpr int bt_d = 7;
constexpr int system_sound_bank = 3;
constexpr int wrong_pin_sound = 0x0D;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);
using DefaultSoundSettingsFn = std::uintptr_t(__cdecl*)();

safetyhook::MidHook g_sort_arc_result_hook;
safetyhook::MidHook g_jump_cursor_hook;
std::optional<std::int32_t> g_jump_target;

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

void play_error_beep()
{
    const std::uintptr_t settings = function_at<DefaultSoundSettingsFn>(game::address(default_sound_settings_rva))();
    const register_calls::EaxEcxCall call{.eax = wrong_pin_sound, .ecx = system_sound_bank, .first = settings};
    static_cast<void>(register_calls::al_of_eax_ecx_call(game::address(snd_play_rva), call));
}

std::optional<std::size_t> next_lobby(std::uintptr_t music_select)
{
    const std::int32_t count = cMusicSelect::song_count.get(music_select);
    const std::int32_t cursor = cMusicSelect::cursor.get(music_select);
    if (count <= 0 || std::cmp_greater(count, music_select_list_capacity) || cursor < 0 || cursor >= count) {
        return std::nullopt;
    }
    const auto songs = cMusicSelect::songs.get(music_select);
    const auto lobbies = cMusicSelect::lobby_songs.get(music_select);
    return next_lobby_position(
        std::span{songs}.first(static_cast<std::size_t>(count)), lobbies, static_cast<std::size_t>(cursor));
}

void on_sort_arc_result(safetyhook::Context& ctx)
{
    const std::uintptr_t music_select = ctx.ebp;
    if (selecting_stack::sort_arc_result.get(ctx.esp) != 0
        || sort_arc_fields::state.get(music_select + cMusicSelect::sort_arc) != sort_arc_ready
        || !lobby_button_pressed()) {
        return;
    }
    const std::optional<std::size_t> target = next_lobby(music_select);
    if (!target) {
        game_log::write("lobbies: no song has a lobby");
        play_error_beep();
        return;
    }
    game_log::write(std::format("lobbies: jump to position {}", *target));
    g_jump_target = static_cast<std::int32_t>(*target);
    selecting_stack::sort_arc_result.set(ctx.esp, sort_arc_jump_cursor);
}

void on_jump_cursor_store(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        ctx.eax = static_cast<std::uintptr_t>(*g_jump_target);
        g_jump_target.reset();
    }
}

}

bool install()
{
    g_sort_arc_result_hook = game::mid_hook_at(selecting_sort_arc_result, on_sort_arc_result);
    g_jump_cursor_hook = game::mid_hook_at(apply_jump_cursor_store, on_jump_cursor_store);
    return g_sort_arc_result_hook && g_jump_cursor_hook;
}

}
