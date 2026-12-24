#include "features/system_sound.h"

#include "hook/game_module.h"
#include "hook/register_calls.h"

namespace dilemma::system_sound {

namespace {

using DefaultSettingsFn = std::uintptr_t(__cdecl*)();

constexpr int bank = 3;

}

void play(const Layout& layout, int Layout::* sound)
{
    const std::uintptr_t settings = function_at<DefaultSettingsFn>(game::address(layout.default_settings))();
    const register_calls::EaxEcxCall call{
        .eax = static_cast<std::uintptr_t>(layout.*sound), .ecx = bank, .first = settings};
    static_cast<void>(register_calls::al_of_eax_ecx_call(game::address(layout.snd_play), call));
}

}
