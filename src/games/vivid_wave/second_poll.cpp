#include "games/vivid_wave/second_poll.h"

#include "core/memory.h"
#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "features/knob_input.h"
#include "games/vivid_wave/song_layout.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::vivid_wave::second_poll {

namespace {

constexpr game::Global<std::uintptr_t> controller{0x88C708};
constexpr game::Function<void (*)()> update_pads{0x541400};
constexpr std::size_t pad_slots = 24;
using Pads = std::array<std::uintptr_t, pad_slots>;
constexpr game::Global<Pads> pads{0x89D7A0};
constexpr game::Global<std::uint32_t> buttons_held{0x886C68};
constexpr game::Global<std::array<std::uint8_t, 2>> service_state{0x886C60};
constexpr game::Global<std::uint8_t> service_request{0x886A8F};

constexpr std::uintptr_t controller_readings = 0x48;
constexpr std::size_t controller_readings_size = 0xB0;
constexpr std::uintptr_t controller_test_holds = 0x118;
constexpr std::size_t controller_test_holds_size = 0x8;
constexpr std::size_t knob_pad_size = 0x38;
constexpr std::uint32_t note_buttons = 0x3F;

namespace CBI2ADevice {
constexpr std::uintptr_t poll_slot = 0x28;
}

using Poll = void (*)(std::uintptr_t device);

struct Undo {
    SavedBytes<controller_readings_size> readings;
    SavedBytes<controller_test_holds_size> test_holds;
    SavedBytes<sizeof(service_state.get())> service;
    SavedBytes<sizeof(service_request.get())> service_request;
    SavedBytes<knob_pad_size> left_pad;
    SavedBytes<knob_pad_size> right_pad;
};

Undo g_undo;

void save_for_next_poll(std::uintptr_t play)
{
    g_undo.readings.save(controller.get() + controller_readings);
    g_undo.test_holds.save(controller.get() + controller_test_holds);
    g_undo.service.save(service_state.address());
    g_undo.service_request.save(service_request.address());
    g_undo.left_pad.save(song_layout::play::left_pad.get(play));
    g_undo.right_pad.save(song_layout::play::right_pad.get(play));
}

void poll_ahead(std::uintptr_t device)
{
    knob_input::begin_poll_ahead();
    const auto poll = read<std::uintptr_t>(read<std::uintptr_t>(device) + CBI2ADevice::poll_slot);
    function_at<Poll>(poll)(device);
}

void update_song_pads(std::uintptr_t play)
{
    const Pads all = pads.get();
    const std::array song_pads{song_layout::play::left_pad.get(play), song_layout::play::right_pad.get(play),
        song_layout::play::buttons.get(play)};
    Pads only_song{};
    std::ranges::copy_if(
        all, only_song.begin(), [&song_pads](std::uintptr_t pad) { return std::ranges::contains(song_pads, pad); });
    pads.set(only_song);
    update_pads.get()();
    pads.set(all);
}

}

Edges read_inputs(std::uintptr_t play)
{
    const std::uintptr_t buttons = song_layout::play::buttons.get(play);
    const std::uint32_t global_held = buttons_held.get();
    const std::uint32_t pad_held = song_layout::buttons::held.get(buttons);
    save_for_next_poll(play);
    poll_ahead(controller.get());
    update_song_pads(play);
    buttons_held.set(song_halves::held_after_second_poll(global_held, buttons_held.get()));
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
    g_undo.service_request.restore();
    g_undo.left_pad.restore();
    g_undo.right_pad.restore();
    knob_input::undo_poll_ahead();
}

}
