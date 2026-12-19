#include "games/gravity_wars/second_song_update.h"

#include "games/gravity_wars/early_presses.h"
#include "games/gravity_wars/lane_halfway.h"
#include "games/gravity_wars/second_poll.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::second_song_update {

namespace {

namespace play = song_layout::play;
namespace work = song_layout::work;

constexpr CodeSite update_start{0x119EA2, {0xFF, 0x85, 0x8C, 0x01, 0x00}};
constexpr std::uintptr_t lasers_update = 0x11A13C;
constexpr CodeSite chart_events{0x11A1EF, {0xE8, 0x6C, 0x94, 0x00, 0x00}};
constexpr std::uintptr_t lane_update = 0x11A31F;
constexpr CodeSite scroll_speed{0x11A325, {0x8B, 0x45, 0x0C, 0x85, 0xC0}};
constexpr std::uintptr_t button_lamps = 0x11A3F7;
constexpr std::uintptr_t lane_layers = 0x11A451;
constexpr CodeSite hud_values{0x11A5BC, {0x8B, 0x55, 0x04, 0x8B, 0x42}};
constexpr std::uintptr_t judgement_text = 0x11A6CB;
constexpr CodeSite hud_update{0x11A701, {0xB8, 0x88, 0xB4, 0x29, 0x10}};
constexpr std::uintptr_t update_end = 0x11AE42;
constexpr CodeSite place_hud{0x22420, {0x83, 0xEC, 0x08, 0x53, 0x55}};
constexpr CodeSite play_deleted{0x119C00, {0x56, 0x8B, 0xF1, 0xE8, 0x18}};
constexpr game::Function<char(__thiscall*)(std::uintptr_t)> update_play{0x119E90};
constexpr game::Global<double> scroll_fraction{0x8143D28};
constexpr game::Global<std::uint32_t> last_sequence_event{0xC3EE794};
constexpr double half_tick = 0.5;
constexpr float half_step = 0.5F;
constexpr std::int32_t no_judgement = -1;

std::uintptr_t g_play = 0;
bool g_running = false;
bool g_shown = false;
bool g_buttons_changed = false;

void on_update_start(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(lasers_update);
    } else {
        g_play = ctx.ebp;
    }
}

void on_chart_events(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(lane_update);
    }
}

void on_scroll_speed(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(g_buttons_changed ? button_lamps : lane_layers);
    }
}

void on_hud_values(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.eip = game::address(judgement_text);
    }
}

void on_hud_update(safetyhook::Context& ctx)
{
    if (g_running) {
        ctx.esi = last_sequence_event.get();
        ctx.eip = game::address(update_end);
    }
}

void on_play_deleted(safetyhook::Context& ctx)
{
    if (ctx.ecx == g_play) {
        g_play = 0;
        g_shown = false;
    }
}

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{update_start, on_update_start},
    Hook{chart_events, on_chart_events},
    Hook{scroll_speed, on_scroll_speed},
    Hook{hud_values, on_hud_values},
    Hook{hud_update, on_hud_update},
    Hook{play_deleted, on_play_deleted},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

bool song_moves(std::uintptr_t song)
{
    return work::playing.get(song) != 0 && work::tick.get(song) > 0
        && work::tick.get(song) > work::previous_tick.get(song);
}

template <typename T> class Temporarily {
public:
    Temporarily(const Field<T>& field, std::uintptr_t object, const T& value)
        : m_field{field}, m_object{object}, m_before{field.get(object)}
    {
        field.set(object, value);
    }

    ~Temporarily() { m_field.set(m_object, m_before); }

    Temporarily(const Temporarily&) = delete;
    Temporarily& operator=(const Temporarily&) = delete;
    Temporarily(Temporarily&&) = delete;
    Temporarily& operator=(Temporarily&&) = delete;

private:
    Field<T> m_field;
    std::uintptr_t m_object;
    T m_before;
};

void update_background_halfway(std::uintptr_t song_play)
{
    namespace background = song_layout::background;
    const std::uintptr_t scenery = play::background.get(song_play);
    if (scenery == 0) {
        update_play.get()(song_play);
        return;
    }
    const float step = background::scroll_step.get(scenery) * background::scroll_rate.get(scenery);
    const Temporarily scroll{background::scroll, scenery, background::scroll.get(scenery) - step * half_step};
    update_play.get()(song_play);
}

void update_halfway(std::uintptr_t song_play, std::uintptr_t song)
{
    const Temporarily previous_tick{work::previous_tick, song, work::tick.get(song)};
    const Temporarily chain_tick{song_layout::notes::chain_tick, play::notes.get(song_play), std::uint8_t{0}};
    const double frame_start_fraction = scroll_fraction.get();
    scroll_fraction.set(frame_start_fraction + half_tick);
    lane_halfway::begin(song_play);
    g_running = true;
    update_background_halfway(song_play);
    g_running = false;
    lane_halfway::end();
    scroll_fraction.set(frame_start_fraction);
}

}

bool install()
{
    if (!std::ranges::all_of(hooks, [](const Hook& hook) { return game::matches(hook.site); })
        || !game::matches(place_hud) || !lane_halfway::install() || !early_presses::install()) {
        return false;
    }
    std::ranges::transform(
        hooks, g_hooks.begin(), [](const Hook& hook) { return game::mid_hook_at(hook.site, hook.callback); });
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void start_frame()
{
    if (g_shown) {
        second_poll::undo_before_next_poll();
        lane_halfway::undo_before_next_frame();
    }
    g_play = 0;
    g_shown = false;
}

bool run()
{
    if (g_play == 0 || !song_moves(play::work.get(g_play))) {
        return false;
    }
    const std::uintptr_t song = play::work.get(g_play);
    const std::int32_t judgement = work::judgement.get(song);
    const std::int32_t judged_kind = work::judged_kind.get(song);
    const second_poll::Edges edges = second_poll::read_inputs(g_play);
    g_buttons_changed = (edges.pressed | edges.released) != 0;
    work::judgement.set(song, no_judgement);
    early_presses::judge_as_next_tick(edges.pressed);
    update_halfway(g_play, song);
    register_calls::eax_of_eax_call(game::address(place_hud.rva), play::hud.get(g_play));
    early_presses::judge_as_this_tick();
    if (work::judgement.get(song) == no_judgement) {
        work::judgement.set(song, judgement);
        work::judged_kind.set(song, judged_kind);
    }
    g_shown = true;
    return true;
}

}
