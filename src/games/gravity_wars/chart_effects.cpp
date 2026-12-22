#include "games/gravity_wars/chart_effects.h"

#include "core/memory.h"
#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace dilemma::gravity_wars::chart_effects {

namespace {

using song_halves::ChartEffect;

constexpr PerEdition<CodeSite> effects_run{
    .gravity_wars{0x123000, {0x83, 0xEC, 0x18, 0x53, 0x8B}},
    .heavenly_haven{0x136110, {0x83, 0xEC, 0x18, 0x53, 0x8B}},
};
constexpr PerEdition<CodeSite> effect_set{
    .gravity_wars{0x123391, {0xE8, 0x4A, 0xA9, 0xFF, 0xFF}},
    .heavenly_haven{0x136490, {0xE8, 0x4B, 0x66, 0xFF, 0xFF}},
};
constexpr PerEdition<game::Function<void(__stdcall*)(std::uintptr_t, std::int32_t, std::int32_t)>> run_effects{
    .gravity_wars{0x123000},
    .heavenly_haven{0x136110},
};
constexpr PerEdition<std::uintptr_t> set_effect{.gravity_wars = 0x11DCE0, .heavenly_haven = 0x12CAE0};

namespace stack {
constexpr Field<float> value{0x0};
constexpr Field<std::int32_t> event_offset{0x1C};
}

namespace chart {
constexpr PerEdition<Field<std::uintptr_t>> events{.gravity_wars{0x94}, .heavenly_haven{0xAC}};
constexpr PerEdition<Field<std::int32_t>> event_count{.gravity_wars{0x98}, .heavenly_haven{0xB0}};
constexpr PerEdition<std::uintptr_t> started{.gravity_wars = 0x9C, .heavenly_haven = 0xB4};
constexpr std::size_t most_events = 300;
constexpr std::uintptr_t finished_after_started = most_events;
constexpr std::size_t flags_size = most_events * 2;
}

namespace event {
constexpr std::uintptr_t stride = 0x20;
constexpr Field<std::int32_t> kind{0xC};
constexpr std::array switches{13, 14};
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
    const ChartEffect effect{.event = stack::event_offset.get(ctx.esp),
        .kind = ctx.eax,
        .objects = ctx.edi,
        .value = stack::value.get(ctx.esp)};
    if (g_looking_ahead) {
        g_next.push_back(effect);
        ctx.eax = no_effect;
    } else {
        g_now.push_back(effect);
    }
}

constexpr std::array hooks{
    EditionHook{effects_run, on_effects_run},
    EditionHook{effect_set, on_effect_set},
};

void hold_switches(std::uintptr_t song_chart)
{
    const std::uintptr_t events = chart::events->get(song_chart);
    const auto count = std::min(static_cast<std::size_t>(chart::event_count->get(song_chart)), chart::most_events);
    const std::uintptr_t finished = song_chart + *chart::started + chart::finished_after_started;
    for (std::size_t index = 0; index < count; ++index) {
        if (std::ranges::contains(event::switches, event::kind.get(events + index * event::stride))) {
            write<std::uint8_t>(finished + index, 1);
        }
    }
}

void look_ahead(std::uintptr_t song_chart, std::int32_t tick)
{
    SavedBytes<chart::flags_size> flags;
    flags.save(song_chart + *chart::started);
    hold_switches(song_chart);
    g_next.clear();
    g_looking_ahead = true;
    run_effects->get()(song_chart, tick, tick);
    g_looking_ahead = false;
    flags.restore();
}

void apply(std::span<const ChartEffect> effects)
{
    for (const ChartEffect& effect : effects) {
        register_calls::eax_of_recorded_call(game::address(*set_effect),
            {.eax = effect.kind, .edi = effect.objects, .first = std::bit_cast<std::uint32_t>(effect.value)});
    }
}

}

bool install()
{
    return edition_hooks::match(hooks) && edition_hooks::install(hooks, g_hooks);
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
