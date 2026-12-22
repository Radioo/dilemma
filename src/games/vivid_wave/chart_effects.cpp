#include "games/vivid_wave/chart_effects.h"

#include "core/memory.h"
#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace dilemma::vivid_wave::chart_effects {

namespace {

using song_halves::ChartEffect;

constexpr CodeSite effects_run{0x53F890, {0x48, 0x8B, 0xC4, 0x44, 0x89}};
constexpr CodeSite effect_set{0x53FBBB, {0xE8, 0xC0, 0x58, 0xFF, 0xFF}};
constexpr game::Function<void (*)(std::uintptr_t, std::int32_t, std::int32_t)> run_effects{0x53F890};
constexpr game::Function<void (*)(std::uintptr_t, std::int32_t, float)> set_effect{0x535480};

namespace chart {
constexpr Field<std::uintptr_t> events{0xF0};
constexpr Field<std::int32_t> event_count{0xF8};
constexpr std::uintptr_t started = 0xFC;
constexpr std::size_t most_events = 1024;
constexpr std::uintptr_t finished = started + most_events;
constexpr std::size_t flags_size = most_events * 2;
}

namespace event {
constexpr std::uintptr_t stride = 0x28;
constexpr Field<std::int32_t> kind{0x14};
constexpr std::array switches{13, 14, 44};
}

constexpr std::uintptr_t no_effect = 0;

std::array<safetyhook::MidHook, 2> g_hooks;
std::vector<ChartEffect> g_now;
std::vector<ChartEffect> g_next;
bool g_looking_ahead = false;
bool g_shown = false;

void on_effects_run(safetyhook::Context&)
{
    if (!g_looking_ahead) {
        g_now.clear();
        g_shown = false;
    }
}

void on_effect_set(safetyhook::Context& ctx)
{
    const ChartEffect effect{.event = static_cast<std::int32_t>(ctx.rdi),
        .kind = static_cast<std::uint32_t>(ctx.rdx),
        .objects = ctx.rcx,
        .value = ctx.xmm2.f32[0]};
    if (g_looking_ahead) {
        g_next.push_back(effect);
        ctx.rdx = no_effect;
    } else {
        g_now.push_back(effect);
    }
}

constexpr std::array hooks{
    CodeHook{effects_run, on_effects_run},
    CodeHook{effect_set, on_effect_set},
};

void hold_switches(std::uintptr_t song_chart)
{
    const std::uintptr_t events = chart::events.get(song_chart);
    const auto count = std::min(static_cast<std::size_t>(chart::event_count.get(song_chart)), chart::most_events);
    for (std::size_t index = 0; index < count; ++index) {
        if (std::ranges::contains(event::switches, event::kind.get(events + index * event::stride))) {
            write<std::uint8_t>(song_chart + chart::finished + index, 1);
        }
    }
}

void look_ahead(std::uintptr_t song_chart, std::int32_t tick)
{
    SavedBytes<chart::flags_size> flags;
    flags.save(song_chart + chart::started);
    hold_switches(song_chart);
    g_next.clear();
    g_looking_ahead = true;
    run_effects.get()(song_chart, tick, tick);
    g_looking_ahead = false;
    flags.restore();
}

void apply(std::span<const ChartEffect> effects)
{
    for (const ChartEffect& effect : effects) {
        set_effect.get()(effect.objects, static_cast<std::int32_t>(effect.kind), effect.value);
    }
}

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void show_halfway(std::uintptr_t play)
{
    if (g_now.empty()) {
        return;
    }
    const std::int32_t tick = song_layout::work::tick.get(song_layout::play::work.get(play));
    look_ahead(song_layout::play::chart.get(play), tick + 1);
    apply(song_halves::effects_halfway(g_now, g_next));
    g_shown = true;
}

void undo_before_next_frame()
{
    if (g_shown) {
        apply(g_now);
        g_shown = false;
    }
}

}
