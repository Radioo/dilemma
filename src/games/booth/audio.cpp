#include "games/booth/audio.h"
#include "core/units.h"
#include "hook/game_module.h"

#include "core/asio_output.h"
#include "core/dsound_emu.h"
#include "core/output_pairs.h"
#include "features/amp_volume.h"
#include "games/booth/game_layout.h"
#include "games/booth/play_offsets.h"
#include "games/booth/snd_play.h"
#include "hook/game_log.h"

#include <windows.h>

#include <dsound.h>

#include <format>
#include <optional>

namespace dilemma::booth::audio {

namespace {

using DirectSoundCreate8Fn = HRESULT(WINAPI*)(LPCGUID device, LPDIRECTSOUND8* out, LPUNKNOWN outer);

constexpr double ticks_per_second = 60.0;
constexpr double clock_lead_ticks = 4.0;
constexpr double judgement_shift_ticks = 3.0;
constexpr double on_beat_lead_seconds = (clock_lead_ticks - judgement_shift_ticks) / ticks_per_second;

asio_output::Request g_request;
double g_song_lead_seconds = on_beat_lead_seconds;
bool g_song_locked = false;
DirectSoundCreate8Fn g_real_direct_sound_create8 = nullptr;

HRESULT WINAPI asio_direct_sound_create8(LPCGUID device, LPDIRECTSOUND8* out, LPUNKNOWN outer)
{
    IDirectSound8* emulated = dsound_emu::create_device();
    const int outputs = asio_output::open(g_request, dsound_emu::render, game_log::write).outputs;
    if (outputs > 0) {
        game_log::write("audio: DirectSound replaced, mixing to ASIO");
        g_song_locked = true;
        if (outputs == output_pairs::all_outputs) {
            amp_volume::mix_in_software(layout::globals::amp_volume_import);
        }
        *out = emulated;
        return DS_OK;
    }
    game_log::write("audio: ASIO could not be opened, using DirectSound");
    return g_real_direct_sound_create8(device, out, outer);
}

double milliseconds(std::int64_t frames)
{
    return static_cast<double>(frames) * units::milliseconds_per_second / asio_output::sample_rate;
}

void report_finished_song()
{
    const std::optional<SongSyncReport> report = dsound_emu::take_song_report();
    if (!report) {
        return;
    }
    game_log::write(std::format("song sync: first block at song frame {} ({:.1f} ms), {} blocks, worst clock error {} "
                                "frames ({:.2f} ms), {} one-frame corrections, {} resyncs",
        report->first_frame, milliseconds(report->first_frame), report->blocks, report->worst_error_frames,
        milliseconds(report->worst_error_frames), report->nudges, report->resyncs));
}

void begin_song_batch()
{
    dsound_emu::begin_song_batch(layout::game_work::start_qpc.get(game::address(layout::globals::game_work)),
        g_song_lead_seconds - play_offsets::audio_ms() / units::milliseconds_per_second);
}

void end_song_batch()
{
    dsound_emu::end_song_batch();
}

}

bool song_locked()
{
    return g_song_locked;
}

void install_asio(const Config& config)
{
    if (layout::globals::sound_device.get() != 0
        || !snd_play::observe_songs({report_finished_song, begin_song_batch, end_song_batch})) {
        game_log::write("audio: too late or unknown build, ASIO output not installed");
        return;
    }
    g_request = {.driver_name = config.asio_device, .outputs = config.asio_outputs};
    g_song_lead_seconds = on_beat_lead_seconds - config.audio_offset_ms / units::milliseconds_per_second;
    const std::uintptr_t slot = game::address(layout::globals::direct_sound_create8_import);
    g_real_direct_sound_create8 = read<DirectSoundCreate8Fn>(slot);
    game::replace_import(slot, &asio_direct_sound_create8);
}

}
