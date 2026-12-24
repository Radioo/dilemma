#include "games/gravity_wars/saved_offsets.h"

#include "core/memory.h"
#include "features/profile_settings.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/offset_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::gravity_wars::saved_offsets {

namespace {

namespace layout = offset_layout;

constexpr PerEdition<CodeSite> game_save_sender{
    .gravity_wars{0x1D3350, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
    .heavenly_haven{0x219100, {0x83, 0xEC, 0x18, 0xA1, 0x50}},
};
constexpr CodeSite load_parsed_in_gravity_wars{0x1D14DB, {0xB0, 0x01, 0x5D, 0x59, 0xC3}};
constexpr CodeSite load_receiver_in_heavenly_haven{0x216FA0, {0x56, 0xE8, 0x2A, 0xB5, 0xF9}};
constexpr std::uintptr_t response_on_stack = 0x10;

safetyhook::InlineHook g_save_hook;
safetyhook::MidHook g_load_parsed_hook;
safetyhook::InlineHook g_load_receiver_hook;

char __cdecl hooked_game_save_sender(int call, std::uintptr_t request)
{
    const char built = g_save_hook.ccall<char>(call, request);
    if (built != 0) {
        profile_settings::append(layout::globals::property_node_create_import->get(), request);
    }
    return built;
}

void read_offsets(std::uintptr_t response)
{
    profile_settings::read(
        layout::globals::property_search_import->get(), layout::globals::property_node_refer_import->get(), response);
}

void on_game_load_parsed(safetyhook::Context& ctx)
{
    read_offsets(read<std::uintptr_t>(ctx.esp + response_on_stack));
}

char __cdecl hooked_game_load_receiver(int call, std::uintptr_t response)
{
    const char parsed = g_load_receiver_hook.ccall<char>(call, response);
    read_offsets(response);
    return parsed;
}

bool follow_loads()
{
    if (running_edition() == Edition::heavenly_haven) {
        g_load_receiver_hook = game::inline_hook_at(load_receiver_in_heavenly_haven, &hooked_game_load_receiver);
        return static_cast<bool>(g_load_receiver_hook);
    }
    g_load_parsed_hook = game::mid_hook_at(load_parsed_in_gravity_wars, on_game_load_parsed);
    return static_cast<bool>(g_load_parsed_hook);
}

}

bool install()
{
    if (!game::matches(*game_save_sender) || !follow_loads()) {
        return false;
    }
    g_save_hook = game::inline_hook_at(*game_save_sender, &hooked_game_save_sender);
    return static_cast<bool>(g_save_hook);
}

}
