#include "games/booth/saved_offsets.h"

#include "features/profile_settings.h"
#include "games/booth/game_layout.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::booth::saved_offsets {

namespace {

constexpr CodeSite game_save_sender{0x89EC0, {0x83, 0xEC, 0x20, 0xA1, 0x00}};
constexpr CodeSite game_load_receiver{0x89160, {0x83, 0xEC, 0x10, 0xA1, 0x00}};

safetyhook::InlineHook g_save_hook;
safetyhook::InlineHook g_load_hook;

char __cdecl hooked_game_save_sender(int call, std::uintptr_t request)
{
    const char built = g_save_hook.ccall<char>(call, request);
    if (built != 0) {
        profile_settings::append(layout::globals::property_node_create_import.get(), request);
    }
    return built;
}

char __cdecl hooked_game_load_receiver(int call, std::uintptr_t response)
{
    const char parsed = g_load_hook.ccall<char>(call, response);
    profile_settings::read(
        layout::globals::property_search_import.get(), layout::globals::property_node_refer_import.get(), response);
    return parsed;
}

}

bool install()
{
    if (!game::matches(game_save_sender) || !game::matches(game_load_receiver)) {
        return false;
    }
    g_save_hook = game::inline_hook_at(game_save_sender, &hooked_game_save_sender);
    g_load_hook = game::inline_hook_at(game_load_receiver, &hooked_game_load_receiver);
    return static_cast<bool>(g_save_hook) && static_cast<bool>(g_load_hook);
}

}
