#include "games/booth/snd_play.h"

#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <cstdint>
#include <optional>

namespace dilemma::booth::snd_play {

namespace {

constexpr CodeSite snd_play{0x78D20, {0x51, 0x53, 0x8B, 0x5C, 0x24}};
constexpr int song_bank = 2;
constexpr int song_sound = 0;

safetyhook::InlineHook g_hook;
std::uintptr_t g_original = 0;
std::optional<SongObserver> g_songs;

bool call_original(int sound, int bank, std::uintptr_t settings, int flags)
{
    const register_calls::EaxEcxCall call{.eax = static_cast<std::uint32_t>(sound),
        .ecx = static_cast<std::uint32_t>(bank),
        .first = settings,
        .second = static_cast<std::uint32_t>(flags)};
    return register_calls::al_of_eax_ecx_call(g_original, call) != 0;
}

bool __cdecl play(int sound, int bank, std::uintptr_t settings, int flags)
{
    if (!g_songs) {
        return call_original(sound, bank, settings, flags);
    }
    g_songs->before_any();
    if (bank != song_bank || sound != song_sound) {
        return call_original(sound, bank, settings, flags);
    }
    g_songs->song_begins();
    const bool played = call_original(sound, bank, settings, flags);
    g_songs->song_started();
    return played;
}

__declspec(naked) void snd_play_thunk()
{
    __asm {
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        push ecx
        push eax
        call play
        add esp, 16
        ret 8
    }
}

bool install_hook()
{
    if (g_original != 0) {
        return true;
    }
    g_hook = game::inline_hook_at(snd_play, &snd_play_thunk);
    if (!g_hook) {
        return false;
    }
    g_original = address_of(g_hook.trampoline().data());
    return true;
}

}

bool observe_songs(const SongObserver& observer)
{
    g_songs = observer;
    return install_hook();
}

}
