#include "games/vivid_wave/timing_offsets.h"

#include "games/vivid_wave/player_settings.h"
#include "games/vivid_wave/song_layout.h"
#include "games/vivid_wave/song_play.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::vivid_wave::timing_offsets {

namespace {

using ApplyPictureFn = std::uint32_t (*)(int value);
using GetParamFn = int (*)(int group, int param);
using SetParamFn = std::uintptr_t (*)(int group, int param, int value);
using EventRunsFn = bool (*)(const char* name);

constexpr CodeSite apply_picture{0x525880, {0xF2, 0x0F, 0x10, 0x05, 0xA0}};
constexpr CodeSite get_param{0x5E5040, {0x40, 0x53, 0x48, 0x83, 0xEC}};
constexpr CodeSite set_param{0x5E3910, {0x48, 0x89, 0x5C, 0x24, 0x08}};
constexpr CodeSite event_runs{0x5DB240, {0x48, 0x89, 0x5C, 0x24, 0x08}};
constexpr game::Global<std::uintptr_t> player_params{0x886930};
constexpr const char* sound_offset_event = "PLAYERJUDGEADJ_ENABLE";
constexpr int value_per_step = -2500;
constexpr int option_group = 1;
constexpr int sound_offset_param = 50;

void show_in_song(const Field<std::int32_t>& field, int offset)
{
    if (const std::uintptr_t play = song_play::current(); play != 0) {
        field.set(song_layout::play::hud.get(play), offset);
    }
}

}

bool matches_build()
{
    return game::matches(apply_picture) && game::matches(get_param) && game::matches(set_param)
        && game::matches(event_runs);
}

int picture()
{
    return player_settings::get(player_settings::picture_offset) / value_per_step;
}

void set_picture(int offset)
{
    const int value = offset * value_per_step;
    player_settings::set(player_settings::picture_offset, value);
    if (song_play::current() != 0) {
        function_at<ApplyPictureFn>(game::address(apply_picture.rva))(value);
        show_in_song(song_layout::hud::picture_offset, offset);
    }
}

bool sound_works()
{
    return player_params.get() != 0 && function_at<EventRunsFn>(game::address(event_runs.rva))(sound_offset_event);
}

int sound()
{
    return player_params.get() == 0
        ? 0
        : function_at<GetParamFn>(game::address(get_param.rva))(option_group, sound_offset_param);
}

void set_sound(int offset)
{
    if (!sound_works()) {
        return;
    }
    function_at<SetParamFn>(game::address(set_param.rva))(option_group, sound_offset_param, offset);
    show_in_song(song_layout::hud::sound_offset, offset);
}

}
