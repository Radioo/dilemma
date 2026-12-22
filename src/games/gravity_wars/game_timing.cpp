#include "games/gravity_wars/game_timing.h"

#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::gravity_wars::game_timing {

namespace {

namespace editor {
constexpr CodeSite opened{0x11A082, {0xE8, 0x19, 0xA9, 0x03, 0x00}};
constexpr CodeSite value_shown{0x1198E3, {0xE8, 0xF8, 0x1F, 0x08, 0x00}};
}

namespace keys {
constexpr CodeSite raised{0x1287C6, {0xE8, 0xC5, 0xE5, 0xF1, 0xFF}};
constexpr CodeSite lowered{0x1287D6, {0xE8, 0xB5, 0xE5, 0xF1, 0xFF}};
constexpr CodeSite value_shown{0x127FD6, {0xE8, 0xA5, 0xF2, 0xEE, 0xFF}};
}

safetyhook::MidHook g_value_shown_hook;

bool __fastcall editor_closed(int)
{
    return false;
}

std::int32_t __cdecl no_timing()
{
    return 0;
}

bool __cdecl key_not_pressed(int)
{
    return false;
}

void show_no_timing(safetyhook::Context& ctx)
{
    ctx.ecx = 0;
}

bool switch_off_editor()
{
    return game::redirect_call(editor::opened, &editor_closed) && game::redirect_call(editor::value_shown, &no_timing);
}

bool switch_off_keys()
{
    g_value_shown_hook = game::mid_hook_at(keys::value_shown, show_no_timing);
    return g_value_shown_hook && game::redirect_call(keys::raised, &key_not_pressed)
        && game::redirect_call(keys::lowered, &key_not_pressed);
}

}

bool switch_off()
{
    return running_edition() == Edition::heavenly_haven ? switch_off_keys() : switch_off_editor();
}

}
