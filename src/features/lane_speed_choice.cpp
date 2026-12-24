#include "features/lane_speed_choice.h"

#include "core/lane_speed.h"
#include "features/hi_speed_limit.h"

#include <optional>
#include <utility>

namespace dilemma::lane_speed_choice {

namespace {

namespace limit = hi_speed_limit;

constexpr std::int32_t most_before_unlock = 48;
constexpr Field<std::uintptr_t> scene_work{0x04};

namespace speed_pad {
constexpr Field<std::int32_t> most{0x10};
constexpr Field<std::int32_t> value{0x18};
}

namespace game_work {
constexpr Field<std::int32_t> most_speed{0x18};
}

Layout g_layout;
safetyhook::MidHook g_pad_hook;
std::optional<int> g_wanted;

void on_pad_read(safetyhook::Context& ctx)
{
    const std::optional<int> wanted = std::exchange(g_wanted, std::nullopt);
    if (!wanted) {
        return;
    }
    const std::uintptr_t pad = g_layout.speed_pad.get(ctx.ebp);
    if (*wanted > most_before_unlock) {
        game_work::most_speed.set(scene_work.get(ctx.ebp), limit::limit);
        speed_pad::most.set(pad, limit::pad_limit);
    }
    speed_pad::value.set(pad, *wanted * limit::pad_units_per_sixteenth);
}

bool in_song()
{
    return g_layout.scene.get() == g_layout.song_scene;
}

}

bool install(const Layout& layout)
{
    g_layout = layout;
    g_pad_hook = game::mid_hook_at(layout.pad_read, on_pad_read);
    return static_cast<bool>(g_pad_hook);
}

int tenths()
{
    const int sixteenths
        = in_song() ? g_layout.song_speed.get() : static_cast<int>(g_layout.profile_speeds.front().get());
    return lane_speed::tenths_of(sixteenths);
}

void set_tenths(int tenths)
{
    const int sixteenths = lane_speed::sixteenths_of(tenths);
    if (in_song()) {
        g_wanted = sixteenths;
        return;
    }
    for (const game::Global<std::uint8_t>& speed : g_layout.profile_speeds) {
        speed.set(static_cast<std::uint8_t>(sixteenths));
    }
}

}
