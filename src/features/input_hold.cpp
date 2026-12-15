#include "features/input_hold.h"

#include "core/memory.h"
#include "core/song_watch.h"
#include "features/machine_handover.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::input_hold {

namespace {

constexpr std::uintptr_t status_buffer_stack = 0x14;
constexpr std::size_t status_buffer_size = 0x40;
using StatusBuffer = std::array<std::uint8_t, status_buffer_size>;

game::Global<std::uint8_t> g_song_playing{0};
game::Global<std::int32_t> g_scene{0};
SongWatch g_song_watch;
UpdateCount g_updates = nullptr;
safetyhook::MidHook g_status_read_hook;
std::optional<StatusBuffer> g_frame_start_status;
bool g_held = false;

void on_status_read(safetyhook::Context& ctx)
{
    const std::uintptr_t buffer = ctx.esp + status_buffer_stack;
    g_held = false;
    const bool in_song = g_song_watch.in_song(g_song_playing.get() != 0, g_scene.get());
    if (machine_handover::frame_start(g_updates())) {
        g_frame_start_status = read<StatusBuffer>(buffer);
        return;
    }
    if (g_frame_start_status && !in_song) {
        write(buffer, *g_frame_start_status);
        g_held = true;
    }
}

}

bool install(const Layout& layout, UpdateCount updates)
{
    if (!game::matches(layout.status_read)) {
        return false;
    }
    g_song_playing = layout.song_playing;
    g_scene = layout.scene;
    g_updates = updates;
    g_status_read_hook = game::mid_hook_at(layout.status_read, on_status_read);
    return static_cast<bool>(g_status_read_hook);
}

bool held()
{
    return g_held;
}

}
