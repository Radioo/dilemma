#include "games/gravity_wars/menu_motions.h"

#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars::menu_motions {

namespace {

constexpr Approach list_approach{.kept_per_frame = 0.7};
constexpr double list_settled = 0.001;
constexpr double wheel_settled = 0.01;
constexpr double map_cursor_settled = 1.5;
constexpr double choice_settled = 0.0042016809;
constexpr double floor_settled = 0.02;
constexpr double pixels_settled = 0.01;
constexpr double card_settled = 0.05;

constexpr std::array music_list{
    Glide{.value = 0xC8,
        .target_kind = GlideTarget::whole,
        .target = 0xC4,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0xD0,
        .stops_at_negative_target = true},
    Glide{.value = 0xDC,
        .target_kind = GlideTarget::whole,
        .target = 0xD8,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0xE4,
        .stops_at_negative_target = true},
};
constexpr std::array narrow_down{
    Glide{.value = 0xFC,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.67},
        .settled = list_settled},
};
constexpr std::array blaster_list{
    Glide{.value = 0x78,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.65},
        .settled = wheel_settled},
};
constexpr std::array skill_levels{
    Glide{.value = 0xAC,
        .target_kind = GlideTarget::whole,
        .target = 0xA8,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array sort_select{
    Glide{.value = 0xA0,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array generator_list{
    Glide{.value = 0x94,
        .target_kind = GlideTarget::whole,
        .target = 0x90,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array station_store{
    Glide{.value = 0x8F480,
        .target_kind = GlideTarget::whole,
        .target = 0x8F470,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array drawn_cards{
    Glide{.value = 0x58,
        .target_kind = GlideTarget::whole,
        .target = 0x54,
        .approach = {.kept_per_frame = 0.6},
        .settled = list_settled},
};
constexpr std::array information_list{
    Glide{.value = 0x7C,
        .target_kind = GlideTarget::real,
        .target = 0x74,
        .approach = {.kept_per_frame = 5.0 / 6.0, .step_limit = 80.0},
        .settled = pixels_settled},
};
constexpr std::array payment_choice{
    Glide{.value = 0x190,
        .target_kind = GlideTarget::whole,
        .target = 0x18C,
        .approach = {.kept_per_frame = 2.0 / 3.0},
        .settled = choice_settled},
};
constexpr std::array floor_results{
    Glide{.value = 0x155C,
        .target_kind = GlideTarget::whole,
        .target = 0x1558,
        .approach = {.kept_per_frame = 0.5, .step_limit = 1.2},
        .settled = floor_settled},
};
constexpr std::array story{
    Glide{.value = 0x110,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array map_cursor{
    Glide{.value = 0x8,
        .target_kind = GlideTarget::real,
        .target = 0x10,
        .approach = {.kept_per_frame = 0.5, .step_limit = 80.0},
        .settled = map_cursor_settled,
        .axes = 2},
    Glide{.value = 0x7E0,
        .target_kind = GlideTarget::real,
        .target = 0x7E4,
        .approach = {.kept_per_frame = 0.5, .step_limit = 0.2},
        .settled = wheel_settled},
};
constexpr std::array appeal_cards{
    Glide{.value = 0x87F8,
        .target_kind = GlideTarget::whole,
        .target = 0x87F4,
        .approach = list_approach,
        .settled = card_settled},
    Glide{.value = 0x8810,
        .target_kind = GlideTarget::whole,
        .target = 0x87F4,
        .approach = list_approach,
        .settled = wheel_settled,
        .stops_at_negative_target = true},
};
constexpr std::array map_target{
    Glide{.value = 0xAC,
        .target_kind = GlideTarget::real,
        .target = 0xB4,
        .approach = {.kept_per_frame = 0.5, .step_limit = 80.0},
        .settled = map_cursor_settled,
        .axes = 2},
};

namespace heavenly_haven {

constexpr std::array music_list{
    Glide{.value = 0x114,
        .target_kind = GlideTarget::whole,
        .target = 0x110,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0x11C,
        .stops_at_negative_target = true},
    Glide{.value = 0x128,
        .target_kind = GlideTarget::whole,
        .target = 0x124,
        .approach = list_approach,
        .settled = wheel_settled,
        .axes = 1,
        .wheel_positions = 0x130,
        .stops_at_negative_target = true},
};
constexpr std::array narrow_down{
    Glide{.value = 0xE8,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.67},
        .settled = list_settled,
        .axes = 2},
};
constexpr std::array floor_narrow_down{
    Glide{.value = 0xB4,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.67},
        .settled = list_settled,
        .axes = 2},
};
constexpr std::array dimension_list{
    Glide{.value = 0x8C,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.65},
        .settled = wheel_settled},
};
constexpr std::array option_select{
    Glide{.value = 0x54,
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array gacha_select{
    Glide{.value = 0xA8,
        .target_kind = GlideTarget::whole,
        .target = 0xA4,
        .approach = list_approach,
        .settled = list_settled},
};
constexpr std::array map_cursor{
    Glide{.value = 0x8,
        .target_kind = GlideTarget::real,
        .target = 0x10,
        .approach = {.kept_per_frame = 0.5, .step_limit = 80.0},
        .settled = map_cursor_settled,
        .axes = 2},
    Glide{.value = 0x6E0,
        .target_kind = GlideTarget::real,
        .target = 0x6E4,
        .approach = {.kept_per_frame = 0.5, .step_limit = 0.2},
        .settled = wheel_settled},
};
constexpr std::array appeal_cards{
    Glide{.value = 0xBF78,
        .target_kind = GlideTarget::whole,
        .target = 0xBF74,
        .approach = list_approach,
        .settled = card_settled},
    Glide{.value = 0xBF90,
        .target_kind = GlideTarget::whole,
        .target = 0xBF74,
        .approach = list_approach,
        .settled = wheel_settled,
        .stops_at_negative_target = true},
};

}

constexpr std::array<Motion, most_motions> gravity_wars_motions{{
    {{0x9C380, {0x83, 0xEC, 0x28, 0x55, 0x8B}}, 0x9C380, Holder::ecx, music_list, {{{0xC4, 0x28}}}},
    {{0xA3580, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xA3580, Holder::esi, narrow_down, {{{0xFC, 0x4}}}},
    {{0x4FE40, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x4FE40, Holder::argument, narrow_down, {{{0xFC, 0x4}}}},
    {{0x93870, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x93870, Holder::ecx, blaster_list, {{{0x78, 0x4}}}},
    {{0xA7FF0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xA7FF0, Holder::ecx, skill_levels, {{{0x94, 0x1}, {0xAC, 0xD}}}},
    {{0xA5840, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xA5840, Holder::ecx, sort_select, {{{0xA0, 0x4}}}},
    {{0x46530, {0x83, 0xEC, 0x08, 0x57, 0x8B}}, 0x46530, Holder::ecx, generator_list, {{{0x94, 0x4}}}, false, true},
    {{0x53AC0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x53AC0, Holder::ecx, station_store, {{{0x8F480, 0x4}}}},
    {{0x48DF0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x48DF0, Holder::ecx, drawn_cards, {{{0x58, 0x4}}}},
    {{0x78370, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x78370, Holder::ecx, information_list, {{{0x74, 0x24}}}, true},
    {{0x8F1D0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x8F1D0, Holder::eax, payment_choice, {{{0x190, 0x4}}}},
    {{0x69EB0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x69EB0, Holder::eax, floor_results, {{{0x155C, 0x4}, {0x3E7C, 0x4}}}},
    {{0x7AF00, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x7AF00, Holder::argument, story, {{{0x110, 0x4}}}},
    {{0xED490, {0x51, 0x53, 0x8B, 0x5C, 0x24}}, 0xED490, Holder::argument, map_cursor, {{{0x8, 0x8}, {0x7E0, 0x4}}}},
    {{0xEB057, {0x8D, 0xB5, 0xAC, 0x00, 0x00}}, 0xEBD60, Holder::ebp, map_target, {{{0xAC, 0x8}}}},
    {{0xD6890, {0x83, 0xEC, 0x68, 0x8B, 0x44}}, drawn_from_fields, Holder::ecx, appeal_cards,
        {{{0x87F8, 0x4}, {0x8810, 0x4}}}},
}};
constexpr std::array heavenly_haven_motions{
    Motion{
        {0xA32D0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xA32D0, Holder::ecx, heavenly_haven::music_list, {{{0x110, 0x28}}}},
    Motion{{0xAEFF0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xAEFF0, Holder::argument, heavenly_haven::narrow_down,
        {{{0xE8, 0x8}}}},
    Motion{{0x221A40, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x221A40, Holder::argument, heavenly_haven::floor_narrow_down,
        {{{0xB4, 0x8}}}},
    Motion{{0x96BD0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x96BD0, Holder::ecx, blaster_list, {{{0x78, 0x4}}}},
    Motion{{0xB6FC0, {0x83, 0xEC, 0x10, 0x53, 0x55}}, 0xB6FC0, Holder::ecx, heavenly_haven::dimension_list,
        {{{0x8C, 0x4}}}},
    Motion{{0xB0CA0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0xB0CA0, Holder::ecx, heavenly_haven::option_select,
        {{{0x54, 0x4}}}},
    Motion{{0x4B960, {0x83, 0xEC, 0x08, 0x53, 0x8B}}, 0x4B960, Holder::ecx, heavenly_haven::gacha_select,
        {{{0xA8, 0x4}}}, false, true},
    Motion{{0x4F190, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x4F190, Holder::ecx, drawn_cards, {{{0x58, 0x4}}}},
    Motion{{0x7B230, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x7B230, Holder::ecx, information_list, {{{0x74, 0x24}}}, true},
    Motion{{0x90F80, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x90F80, Holder::eax, payment_choice, {{{0x190, 0x4}}}},
    Motion{{0x670C0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x670C0, Holder::eax, floor_results,
        {{{0x155C, 0x4}, {0x3F3C, 0x4}}}},
    Motion{{0x22B160, {0x53, 0x8B, 0x5C, 0x24, 0x08}}, 0x22B160, Holder::argument, heavenly_haven::map_cursor,
        {{{0x8, 0x8}, {0x6E0, 0x4}}}},
    Motion{{0x22A310, {0x53, 0x8B, 0x5C, 0x24, 0x08}}, 0x22A310, Holder::argument, map_target, {{{0xAC, 0x8}}}},
    Motion{{0xF26E0, {0x8B, 0x44, 0x24, 0x08, 0x56}}, drawn_from_fields, Holder::ecx, heavenly_haven::appeal_cards,
        {{{0xBF78, 0x4}, {0xBF90, 0x4}}}},
};
static_assert(heavenly_haven_motions.size() <= most_motions);

constexpr PerEdition<std::span<const Motion>> motions{
    .gravity_wars{gravity_wars_motions}, .heavenly_haven{heavenly_haven_motions}};

}

std::span<const Motion> of_this_edition()
{
    return *motions;
}

}
