#include "games/gravity_wars/appeal_card_fades.h"

#include "core/followed.h"
#include "core/menu_poses.h"
#include "core/units.h"
#include "features/drawn_counters.h"
#include "games/gravity_wars/edition_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::gravity_wars::appeal_card_fades {

namespace {

constexpr PerEdition<CodeSite> page_percent_read{
    .gravity_wars{0xD8870, {0x8B, 0xAF, 0x08, 0x88, 0x00}},
    .heavenly_haven{0xF55F7, {0x8B, 0xAF, 0x88, 0xBF, 0x00}},
};
constexpr PerEdition<CodeSite> leaving_percent_scaled{
    .gravity_wars{0xD88BF, {0xF7, 0xE9, 0xC1, 0xFA, 0x02}},
    .heavenly_haven{0xF5674, {0xF7, 0xE9, 0xC1, 0xFA, 0x02}},
};
constexpr PerEdition<Field<std::int32_t>> frames_since_page_turn{
    .gravity_wars{0x880C},
    .heavenly_haven{0xBF8C},
};

constexpr PerEdition<Field<std::int32_t>> entry_percent{
    .gravity_wars{0x8808},
    .heavenly_haven{0xBF88},
};

bool g_second_update = false;
Followed g_page_frames;
Followed g_leaving_percent;

void on_page_percent_read(safetyhook::Context& ctx)
{
    drawn_counters::counts(ctx.edi, *entry_percent, drawn_counters::halfway);
    const std::int32_t frames = frames_since_page_turn->get(ctx.edi);
    if (!g_second_update) {
        g_page_frames.now = frames;
    } else if (g_page_frames.last_step() != 0) {
        ctx.eax
            = static_cast<std::uintptr_t>(menu_poses::turned_page_percent(static_cast<float>(frames) + units::half));
    }
}

void on_leaving_percent_scaled(safetyhook::Context& ctx)
{
    const auto percent = static_cast<std::int32_t>(ctx.ecx);
    if (!g_second_update) {
        g_leaving_percent.now = percent;
    } else {
        ctx.ecx = static_cast<std::uintptr_t>(percent + g_leaving_percent.last_step() / 2);
    }
}

constexpr std::array hooks{
    EditionHook{page_percent_read, on_page_percent_read},
    EditionHook{leaving_percent_scaled, on_leaving_percent_scaled},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return edition_hooks::install(hooks, g_hooks);
}

void start_frame()
{
    g_second_update = false;
    g_page_frames.start_frame();
    g_leaving_percent.start_frame();
}

void show_half_a_frame_ahead()
{
    g_second_update = true;
}

}
