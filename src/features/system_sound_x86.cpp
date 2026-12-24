#include "features/system_sound.h"

#include "hook/game_module.h"
#include "hook/register_calls.h"

namespace dilemma::system_sound {

namespace {

using DefaultSettingsFn = std::uintptr_t(__cdecl*)();

constexpr std::uintptr_t bank = 3;

register_calls::RecordedCall call_of(Call call, std::uintptr_t settings, std::uintptr_t sound)
{
    if (call == Call::sound_on_stack) {
        return {.eax = bank, .first = settings, .second = sound};
    }
    return {.eax = sound, .ecx = bank, .first = settings};
}

}

void play(const Layout& layout, int Layout::* sound)
{
    const std::uintptr_t settings = function_at<DefaultSettingsFn>(game::address(layout.default_settings))();
    register_calls::eax_of_recorded_call(
        game::address(layout.snd_play), call_of(layout.call, settings, static_cast<std::uintptr_t>(layout.*sound)));
}

}
