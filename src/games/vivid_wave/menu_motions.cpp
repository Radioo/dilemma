#include "games/vivid_wave/menu_motions.h"

namespace dilemma::vivid_wave::menu_motions {

namespace {

constexpr Approach list_approach{.kept_per_frame = 0.7};
constexpr Approach panel_approach{.kept_per_frame = 0.65};
constexpr Approach narrow_down_approach{.kept_per_frame = 0.67};
constexpr Approach cursor_approach{.kept_per_frame = 0.5, .step_limit = 80.0};
constexpr double list_settled = 0.001;
constexpr double wheel_settled = 0.01;
constexpr double cursor_settled = 1.5;
constexpr double choice_settled = 0.0042016809;
constexpr double floor_settled = 0.02;
constexpr double card_settled = 0.05;

constexpr std::array payment_choice{
    Glide{.value = 0x87C,
        .target_kind = GlideTarget::whole,
        .target = 0x878,
        .approach = {.kept_per_frame = 2.0 / 3.0},
        .settled = choice_settled},
};
constexpr std::array dimension_list{
    Glide{.value = 0xB4,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = panel_approach,
        .settled = wheel_settled},
};
constexpr std::array panel_cursor{
    Glide{.value = 0xD4,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = panel_approach,
        .settled = wheel_settled},
};
constexpr std::array option_select{
    Glide{.value = 0x78,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array row_list{
    Glide{.value = 0xF4,
        .target_kind = GlideTarget::whole,
        .target = 0xF0,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array floor_results{
    Glide{.value = 0x1588,
        .target_kind = GlideTarget::whole,
        .target = 0x1584,
        .approach = {.kept_per_frame = 0.5, .step_limit = 1.2},
        .settled = floor_settled},
};
constexpr std::array information_list{
    Glide{.value = 0xC0,
        .target_kind = GlideTarget::real,
        .target = 0xB8,
        .approach = {.kept_per_frame = 5.0 / 6.0, .step_limit = 80.0},
        .settled = wheel_settled},
};
constexpr std::array character_card{
    Glide{.value = 0x8,
        .target_kind = GlideTarget::real,
        .target = 0x10,
        .approach = cursor_approach,
        .settled = cursor_settled,
        .axes = 2},
    Glide{.value = 0x84C,
        .target_kind = GlideTarget::real,
        .target = 0x850,
        .approach = {.kept_per_frame = 0.5, .step_limit = 0.2},
        .settled = wheel_settled},
};
constexpr std::array character_panel{
    Glide{.value = 0xF0,
        .target_kind = GlideTarget::real,
        .target = 0xF8,
        .approach = cursor_approach,
        .settled = cursor_settled,
        .axes = 2},
};
constexpr std::array appeal_cards{
    Glide{.value = 0xA0B4,
        .target_kind = GlideTarget::whole,
        .target = 0xA0B0,
        .approach = list_approach,
        .settled = card_settled},
    Glide{.value = 0xA0CC,
        .target_kind = GlideTarget::whole,
        .target = 0xA0B0,
        .approach = list_approach,
        .settled = wheel_settled,
        .stops_at_negative_target = true},
};
constexpr std::array music_list{
    Glide{.value = 0x390,
        .target_kind = GlideTarget::whole,
        .target = 0x38C,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0x398,
        .stops_at_negative_target = true},
    Glide{.value = 0x3A4,
        .target_kind = GlideTarget::whole,
        .target = 0x3A0,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0x3AC,
        .stops_at_negative_target = true},
};
constexpr std::array narrow_down{
    Glide{.value = 0x138,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = narrow_down_approach,
        .settled = wheel_settled,
        .axes = 2},
};

constexpr std::array<Motion, motion_count> motions{{
    {{0x3EF7B0, {0x48, 0x89, 0x5C, 0x24, 0x08}}, payment_choice, {{{0x87C, 0x4}}}},
    {{0x41D660, {0x40, 0x55, 0x41, 0x55, 0x48}}, dimension_list, {{{0xB4, 0x4}}}},
    {{0x442120, {0x40, 0x53, 0x57, 0x48, 0x83}}, panel_cursor, {{{0xD4, 0x4}}}},
    {{0x439530, {0x40, 0x55, 0x53, 0x48, 0x8D}}, option_select, {{{0x78, 0x4}}}},
    {{0x4768A0, {0x40, 0x53, 0x48, 0x83, 0xEC}}, row_list, {{{0xF4, 0x4}}}},
    {{0x497A50, {0x48, 0x81, 0xEC, 0x88, 0x00}}, floor_results, {{{0x1588, 0x4}, {0x4460, 0x4}}}},
    {{0x403FF0, {0x40, 0x55, 0x56, 0x48, 0x8D}}, information_list, {{{0xB8, 0x20}}}, DrawnBy::step, true},
    {{0x4FBE20, {0x48, 0x89, 0x5C, 0x24, 0x08}}, character_card, {{{0x8, 0x8}, {0x84C, 0x4}}}},
    {{0x4FCE50, {0x48, 0x89, 0x5C, 0x24, 0x08}}, character_panel, {{{0xF0, 0x8}}}},
    {{0x4F1B00, {0x40, 0x57, 0x48, 0x81, 0xEC}}, appeal_cards, {{{0xA0B4, 0x4}, {0xA0CC, 0x4}}}, DrawnBy::fields},
    {{0x434580, {0x48, 0x8B, 0xC4, 0x55, 0x41}}, music_list, {{{0x38C, 0x28}}}},
    {{0x4ECCC0, {0x48, 0x8B, 0xC4, 0x48, 0x89}}, narrow_down, {{{0x138, 0x8}}}},
}};

}

std::span<const Motion, motion_count> all()
{
    return motions;
}

}
