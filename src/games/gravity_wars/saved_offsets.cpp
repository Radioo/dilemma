#include "games/gravity_wars/saved_offsets.h"

#include "core/memory.h"
#include "features/profile_offsets.h"
#include "games/gravity_wars/offset_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::gravity_wars::saved_offsets {

namespace {

namespace layout = offset_layout;

constexpr CodeSite game_save_sender{0x1D3350, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr CodeSite game_load_parsed{0x1D14DB, {0xB0, 0x01, 0x5D, 0x59, 0xC3}};
constexpr std::uintptr_t response_on_stack = 0x10;

safetyhook::InlineHook g_save_hook;
safetyhook::MidHook g_load_hook;

char __cdecl hooked_game_save_sender(int call, int request)
{
    const char built = g_save_hook.ccall<char>(call, request);
    if (built != 0) {
        profile_offsets::append(layout::globals::property_node_create_import.get(), request);
    }
    return built;
}

void on_game_load_parsed(safetyhook::Context& ctx)
{
    profile_offsets::read(layout::globals::property_search_import.get(),
        layout::globals::property_node_refer_import.get(), read<int>(ctx.esp + response_on_stack));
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
