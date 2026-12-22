#include "games/gravity_wars/second_poll.h"

#include "core/memory.h"
#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "features/knob_input.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::second_poll {

namespace {

constexpr PerEdition<game::Global<std::uintptr_t>> controller{.gravity_wars{0x3529584}, .heavenly_haven{0x35BD6BC}};
constexpr PerEdition<game::Function<void(__cdecl*)()>> update_pads{.gravity_wars{0x123850}, .heavenly_haven{0x136A90}};
constexpr std::size_t pad_slots = 24;
using Pads = std::array<std::uintptr_t, pad_slots>;
constexpr PerEdition<game::Global<Pads>> pads{.gravity_wars{0x8150148}, .heavenly_haven{0x81D0FF0}};
constexpr PerEdition<game::Global<std::uint32_t>> buttons_held{.gravity_wars{0x3174C8}, .heavenly_haven{0x3A1D80}};
constexpr PerEdition<std::uintptr_t> service_state_rva{.gravity_wars = 0x317425, .heavenly_haven = 0x3A1CC9};
constexpr std::size_t service_state_size = 3;

constexpr std::uintptr_t controller_readings = 0x10;
constexpr std::size_t controller_readings_size = 0x59;
constexpr std::uintptr_t controller_test_holds = 0x90;
constexpr std::size_t controller_test_holds_size = 0x8;
constexpr std::size_t knob_pad_size = 0x2C;
constexpr std::uint32_t note_buttons = 0x3F;

namespace CKFCADevice {
constexpr std::uintptr_t poll_slot = 0x14;
}

using Poll = void(__thiscall*)(std::uintptr_t device);

struct Undo {
    SavedBytes<controller_readings_size> readings;
    SavedBytes<controller_test_holds_size> test_holds;
    SavedBytes<service_state_size> service;
    SavedBytes<knob_pad_size> left_pad;
    SavedBytes<knob_pad_size> right_pad;
};

Undo g_undo;

void save_for_next_poll(std::uintptr_t play)
{
    g_undo.readings.save(controller->get() + controller_readings);
    g_undo.test_holds.save(controller->get() + controller_test_holds);
    g_undo.service.save(game::address(*service_state_rva));
    g_undo.left_pad.save(song_layout::play::left_pad.get(play));
    g_undo.right_pad.save(song_layout::play::right_pad.get(play));
}

void poll_ahead(std::uintptr_t device)
{
    knob_input::begin_poll_ahead();
    const auto poll = read<std::uintptr_t>(read<std::uintptr_t>(device) + CKFCADevice::poll_slot);
    function_at<Poll>(poll)(device);
}

void update_song_pads(std::uintptr_t play)
{
    const Pads all = pads->get();
    const std::array song_pads{song_layout::play::left_pad.get(play), song_layout::play::right_pad.get(play),
        song_layout::play::buttons.get(play)};
    Pads only_song{};
    std::ranges::copy_if(
        all, only_song.begin(), [&song_pads](std::uintptr_t pad) { return std::ranges::contains(song_pads, pad); });
    pads->set(only_song);
    update_pads->get()();
    pads->set(all);
}

}

Edges read_inputs(std::uintptr_t play)
{
    const std::uintptr_t buttons = song_layout::play::buttons.get(play);
    const std::uint32_t global_held = buttons_held->get();
    const std::uint32_t pad_held = song_layout::buttons::held.get(buttons);
    save_for_next_poll(play);
    poll_ahead(controller->get());
    update_song_pads(play);
    buttons_held->set(song_halves::held_after_second_poll(global_held, buttons_held->get()));
    song_layout::buttons::held.set(
        buttons, song_halves::held_after_second_poll(pad_held, song_layout::buttons::held.get(buttons)));
    return {.pressed = song_layout::buttons::pressed.get(buttons) & note_buttons,
        .released = song_layout::buttons::released.get(buttons) & note_buttons};
}

void undo_before_next_poll()
{
    g_undo.readings.restore();
    g_undo.test_holds.restore();
    g_undo.service.restore();
    g_undo.left_pad.restore();
    g_undo.right_pad.restore();
    knob_input::undo_poll_ahead();
}

}
