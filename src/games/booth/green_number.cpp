#include "games/booth/green_number.h"
#include "core/units.h"

#include "core/afp_math.h"
#include "features/afp_clips.h"
#include "games/booth/afp_layout.h"
#include "games/booth/afp_objects.h"
#include "games/booth/game_layout.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::booth::green_number {

namespace {

struct Panel {
    Field<std::uintptr_t> layer;
    const char* speed_tenths;
    const char* bpm_ones;
    const char* bpm_tens;
    float row_gap;
};

constexpr std::array panels{
    Panel{layout::game_hud::matching_panel, "hispeed_0_usr", "bpm_0_usr", "bpm_00_usr", 17.0F},
    Panel{layout::game_hud::song_panel, "usr_speed_0", "usr_bpm_0", "usr_bpm_00", 39.0F},
};

struct Shown {
    std::uintptr_t layer = 0;
    int tenths = 0;
    int container = 0;
    std::array<int, 4> digits{};
    int value = -1;
};

constexpr std::array<const char*, 10> digit_bitmaps{
    "bpm_num0",
    "bpm_num1",
    "bpm_num2",
    "bpm_num3",
    "bpm_num4",
    "bpm_num5",
    "bpm_num6",
    "bpm_num7",
    "bpm_num8",
    "bpm_num9",
};
constexpr std::array<const char*, 4> digit_names{"ones", "tens", "hundreds", "thousands"};
constexpr int max_value = 9999;
constexpr int hi_speed_unit = 16;
constexpr int container_depth = 1;
constexpr afp_clips::Color green{{0.55F, 1.0F, 0.3F, 1.0F}, {0.0F, 90.0F / 255.0F, 0.0F, 0.0F}};

std::array<Shown, panels.size()> g_shown;

bool build(const Panel& panel, std::uintptr_t layer, Shown& shown)
{
    const int afp_layer = layout::BM2DLayer::afp_layer.get(layer);
    const int tenths = afp_clips::find(afp_layer, panel.speed_tenths);
    const int ones = afp_clips::find(afp_layer, panel.bpm_ones);
    const int tens = afp_clips::find(afp_layer, panel.bpm_tens);
    if (!afp_clips::valid(tenths) || !afp_clips::valid(ones) || !afp_clips::valid(tens)) {
        return false;
    }
    const std::uintptr_t tenths_object = afp_objects::object_of(tenths);
    const std::uintptr_t parent = afp_layout::object::parent.get(tenths_object);
    const int container = afp_clips::create(afp_objects::clip_of(parent), "dilemma_green_number", container_depth);
    if (!afp_clips::valid(container)) {
        return false;
    }
    const float digit_scale = afp_objects::local_matrix(tenths_object)[0];
    const float pitch = afp_objects::local_matrix(afp_objects::object_of(ones))[4]
        - afp_objects::local_matrix(afp_objects::object_of(tens))[4];
    for (std::size_t i = 0; i < shown.digits.size(); ++i) {
        shown.digits[i] = afp_clips::create(container, digit_names[i], static_cast<int>(i));
        afp_clips::set_position(shown.digits[i], -pitch / digit_scale * static_cast<float>(i), 0.0F);
    }
    shown.layer = layer;
    shown.tenths = tenths;
    shown.container = container;
    shown.value = -1;
    return true;
}

void follow_hi_speed(const Panel& panel, const Shown& shown)
{
    const std::uintptr_t tenths = afp_objects::object_of(shown.tenths);
    afp_clips::set_matrix(shown.container,
        afp_math::multiply(afp_math::translation(0.0F, panel.row_gap), afp_objects::local_matrix(tenths)));
    afp_clips::set_color(shown.container, afp_math::compose(afp_objects::color_of(tenths), green));
    afp_clips::set_visible(shown.container, afp_objects::is_shown(tenths));
}

void show(Shown& shown, int value)
{
    if (value == shown.value) {
        return;
    }
    shown.value = value;
    int rest = value;
    for (std::size_t i = 0; i < shown.digits.size(); ++i) {
        const bool used = i == 0 || rest > 0;
        afp_clips::set_visible(shown.digits[i], used);
        if (used) {
            afp_clips::show_bitmap(shown.digits[i], digit_bitmaps[rest % units::decimal_base]);
        }
        rest /= units::decimal_base;
    }
}

}

void update(std::uintptr_t hud)
{
    const std::int32_t hi_speed = layout::game_work::hi_speed.get(game::address(layout::globals::game_work));
    const int value = layout::game_hud::bpm.get(hud) * hi_speed / hi_speed_unit;
    for (std::size_t i = 0; i < panels.size(); ++i) {
        const std::uintptr_t layer = panels[i].layer.get(hud);
        Shown& shown = g_shown[i];
        if (layer == 0) {
            continue;
        }
        const bool current
            = shown.layer == layer && afp_clips::valid(shown.container) && afp_clips::valid(shown.tenths);
        if (!current && !build(panels[i], layer, shown)) {
            continue;
        }
        follow_hi_speed(panels[i], shown);
        show(shown, value < max_value ? value : max_value);
    }
}

}
