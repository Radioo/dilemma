#include "features/fast_slow_indicator.h"
#include "core/units.h"

#include "features/afp_clips.h"
#include "features/fast_slow_style.h"
#include "features/near_timing.h"

#include <array>
#include <chrono>
#include <optional>

namespace dilemma::fast_slow_indicator {

namespace {

constexpr const char* name = "dilemma_fast_slow";
constexpr int depth = 2;
constexpr float alpha = 0xA0 / fast_slow_style::byte;
constexpr std::chrono::milliseconds shown_for{750};
constexpr std::array<const char*, 4> letter_names{"l0", "l1", "l2", "l3"};

struct Indicator {
    int layer = 0;
    int clip = 0;
    std::array<int, 4> letters{};
    std::optional<near_timing::Timing> shown;
};

Indicator g_indicator;

bool build(int layer, const Placement& placement)
{
    const int anchor = afp_clips::find(layer, placement.anchor_clip);
    if (!afp_clips::valid(anchor)) {
        return false;
    }
    const int clip = afp_clips::create(afp_clips::root(anchor), name, depth);
    if (!afp_clips::valid(clip)) {
        return false;
    }
    const float width = placement.letter_pitch * static_cast<float>(g_indicator.letters.size());
    afp_clips::set_position(clip, placement.centre_x - width * units::half, placement.text_top - placement.letter_top);
    for (std::size_t i = 0; i < g_indicator.letters.size(); ++i) {
        g_indicator.letters[i] = afp_clips::create(clip, letter_names[i], static_cast<int>(i));
        afp_clips::set_position(g_indicator.letters[i], placement.letter_pitch * static_cast<float>(i), 0.0F);
    }
    afp_clips::set_visible(clip, false);
    g_indicator.layer = layer;
    g_indicator.clip = clip;
    g_indicator.shown.reset();
    return true;
}

}

void update(int afp_layer, const Placement& placement)
{
    if ((g_indicator.layer != afp_layer || !afp_clips::valid(g_indicator.clip)) && !build(afp_layer, placement)) {
        return;
    }
    const std::optional<near_timing::Timing> latest = near_timing::latest_within(shown_for);
    if (latest && g_indicator.shown != latest) {
        const fast_slow_style::Label& label = fast_slow_style::label_of(*latest);
        for (std::size_t i = 0; i < g_indicator.letters.size(); ++i) {
            afp_clips::show_bitmap(g_indicator.letters[i], label.letters[i]);
        }
        afp_clips::set_color(g_indicator.clip, fast_slow_style::painted(label.tone, alpha));
        g_indicator.shown = latest;
    }
    afp_clips::set_visible(g_indicator.clip, latest.has_value());
}

}
