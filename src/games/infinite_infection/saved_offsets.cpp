#include "games/infinite_infection/saved_offsets.h"

#include "features/profile_settings.h"
#include "games/infinite_infection/game_layout.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::saved_offsets {

namespace {

constexpr CodeSite game_save_sender{0xE6E10, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr CodeSite game_load_parsed{0xE61EE, {0x5F, 0x5E, 0xB0, 0x01, 0x5D}};

safetyhook::InlineHook g_save_hook;
safetyhook::MidHook g_load_hook;

char __cdecl hooked_game_save_sender(int call, std::uintptr_t request)
{
    const char built = g_save_hook.ccall<char>(call, request);
    if (built != 0) {
        profile_settings::append(layout::globals::property_node_create_import.get(), request);
    }
    return built;
}

void on_game_load_parsed(safetyhook::Context& ctx)
{
    profile_settings::read(
        layout::globals::property_search_import.get(), layout::globals::property_node_refer_import.get(), ctx.ebp);
}

}

bool install()
{
    if (!game::matches(game_save_sender) || !game::matches(game_load_parsed)) {
        return false;
    }
    g_save_hook = game::inline_hook_at(game_save_sender, &hooked_game_save_sender);
    g_load_hook = game::mid_hook_at(game_load_parsed, on_game_load_parsed);
    return static_cast<bool>(g_save_hook) && static_cast<bool>(g_load_hook);
}

}
