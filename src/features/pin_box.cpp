#include "features/pin_box.h"

#include "core/sighting.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::pin_box {

namespace {

constexpr Field<std::uint32_t> digit_count{0x0C};
constexpr std::uint32_t pin_length = 4;

safetyhook::MidHook g_update_hook;
Sighting g_seen;
bool g_erase_wanted = false;

void on_update(safetyhook::Context& ctx)
{
    g_seen.see();
    const std::uint32_t count = digit_count.get(ctx.esi);
    if (g_erase_wanted && count > 0 && count < pin_length) {
        digit_count.set(ctx.esi, count - 1);
        ctx.ebp = count - 1;
    }
    g_erase_wanted = false;
}

}

bool install(const CodeSite& open_box_update)
{
    g_update_hook = game::mid_hook_at(open_box_update, on_update);
    return static_cast<bool>(g_update_hook);
}

void count_update()
{
    g_seen.count_update();
}

bool is_open()
{
    return g_seen.recent();
}

void erase_digit()
{
    g_erase_wanted = true;
}

}
