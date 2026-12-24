#include "games/booth/song_previews.h"

#include "features/song_previews.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"
#include "hook/stack_values.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>

namespace dilemma::booth::song_previews {

namespace {

constexpr std::uintptr_t samples_in_slot = 0x900E54;

constexpr dilemma::song_previews::Layout layout{
    .thread_create{0xC264C},
    .files{.open{0xC25D8}, .fstat{0xC2698}, .read{0xC25E0}, .close{0xC26DC}},
    .load_file{0x789F0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
    .file_buffer = 0x10BB30,
    .stop_slot = 0x996E0,
    .fill_slot = 0x99650,
    .preview_slot = 4,
    .decode_call{0x9ADB2, {0xE8, 0x99, 0xFA, 0xFF, 0xFF}},
    .decode = 0x9A850,
    .slot{
        .samples_to_fill = [](std::uintptr_t slot, std::size_t) { return slot + samples_in_slot; },
        .samples_size{0x2100E54},
        .format = 0x2100E60,
    },
};

constexpr CodeSite countdown_set{0x4B327, {0x89, 0x88, 0xD0, 0x05, 0x00}};
constexpr CodeSite countdown_read{0x4B358, {0x8B, 0x83, 0xD0, 0x05, 0x00}};
constexpr std::uintptr_t nothing_due = 0x4B4AB;
constexpr game::Global<std::uintptr_t> song_table{0x5128B94};
constexpr std::uintptr_t song_number_of = 0x4D1A0;
constexpr std::int32_t first_song_number = 1;

namespace cMusicSelect {
constexpr Field<std::uint32_t> chosen{0x14};
constexpr std::uintptr_t songs = 0x18;
constexpr Field<std::int32_t> preview_countdown{0x5D0};
}

safetyhook::MidHook g_countdown_set;
safetyhook::MidHook g_countdown_read;

void on_countdown_set(safetyhook::Context& ctx)
{
    const std::uintptr_t chosen = cMusicSelect::chosen.get(ctx.eax);
    const auto song = read<std::uint32_t>(ctx.eax + cMusicSelect::songs + (chosen * sizeof(std::uint32_t)));
    const auto number = static_cast<std::int32_t>(
        register_calls::eax_of_eax_ecx_call(game::address(song_number_of), song_table.get(), song));
    dilemma::song_previews::ask(
        std::format("../data/sound/preview/001_{:04}_pre.2dx", std::max(number, first_song_number)));
}

void on_countdown_read(safetyhook::Context& ctx)
{
    if (cMusicSelect::preview_countdown.get(ctx.ebx) == 0 && dilemma::song_previews::loading()) {
        game::continue_at(ctx, game::address(nothing_due));
    }
}

}

bool install()
{
    if (!game::matches(countdown_set) || !game::matches(countdown_read) || !dilemma::song_previews::install(layout)) {
        return false;
    }
    g_countdown_set = game::mid_hook_at(countdown_set, on_countdown_set);
    g_countdown_read = game::mid_hook_at(countdown_read, on_countdown_read);
    return static_cast<bool>(g_countdown_set) && static_cast<bool>(g_countdown_read);
}

}
