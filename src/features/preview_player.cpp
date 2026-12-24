#include "features/preview_player.h"

#include "core/memory.h"
#include "hook/stack_values.h"

#include <safetyhook.hpp>

namespace dilemma::preview_player {

namespace {

constexpr std::uintptr_t asked_path_on_stack = 0x10;
constexpr Field<std::uint32_t> frames_waited{0x10};

std::uintptr_t g_nothing_due = 0;
void (*g_also_when_asked)() = nullptr;
safetyhook::MidHook g_asked;
safetyhook::MidHook g_due;

void on_asked(safetyhook::Context& ctx)
{
    song_previews::ask(static_cast<const char*>(pointer_at(ctx.esp + asked_path_on_stack)));
    if (g_also_when_asked != nullptr) {
        g_also_when_asked();
    }
}

void on_due(safetyhook::Context& ctx)
{
    if (song_previews::loading()) {
        frames_waited.set(ctx.ebx, ctx.eax);
        game::continue_at(ctx, g_nothing_due);
    }
}

}

bool install(const Layout& layout, const song_previews::Layout& previews)
{
    if (!game::matches(layout.asked) || !game::matches(layout.due) || !song_previews::install(previews)) {
        return false;
    }
    g_nothing_due = game::address(layout.nothing_due);
    g_also_when_asked = layout.also_when_asked;
    g_asked = game::mid_hook_at(layout.asked, on_asked);
    g_due = game::mid_hook_at(layout.due, on_due);
    return static_cast<bool>(g_asked) && static_cast<bool>(g_due);
}

}
