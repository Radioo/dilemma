#include "features/system_sound.h"
#include "hook/game_module.h"

namespace dilemma::system_sound {

namespace {

using PlayFn = bool (*)(std::uintptr_t settings, int bank, int sound, bool looped);

constexpr int bank = 3;

}

void play(const Layout& layout, int Layout::* sound)
{
    function_at<PlayFn>(game::address(layout.snd_play))(0, bank, layout.*sound, false);
}

}
