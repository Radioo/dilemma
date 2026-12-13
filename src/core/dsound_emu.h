#pragma once

#include "core/song_clock.h"

#include <windows.h>

#include <mmsystem.h>

#include <dsound.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::dsound_emu {

enum class PlayCursor {
    mixed,
    heard
};

IDirectSound8* create_device(PlayCursor play_cursor);
void render(float* interleaved, std::size_t frames, std::int64_t audible_qpc);
void begin_song_batch(std::int64_t song_start_qpc, double song_lead_seconds);
void end_song_batch();
[[nodiscard]] std::optional<SongSyncReport> take_song_report();

}
