#include "games/booth/sub_screen_theme.h"

#include "core/units.h"
#include "games/booth/song_catalog.h"
#include "sub_screen/panel_pieces.h"
#include "sub_screen/picture.h"
#include "sub_screen/strip.h"
#include "sub_screen/timer_digits.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <utility>

namespace dilemma::booth::sub_screen_theme {

namespace {

using dilemma::afp_math::Channels;
using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Box;
using dilemma::sub_screen::centered_tab_words;
using dilemma::sub_screen::ImageParts;
using dilemma::sub_screen::Paint;
using dilemma::sub_screen::Strip;
namespace timer_digits = dilemma::sub_screen::timer_digits;

constexpr Strip button_plate{.image = "booth_system/mew_ms_sel",
    .source = {0.0F, 0.0F, 166.0F, 67.0F},
    .left_end = 12.0F,
    .middle = {12.0F, 154.0F},
    .right_start = 154.0F,
    .scale = 1.3F};
constexpr Strip plate_glow{.image = "booth_select/top_moni_eff",
    .source = {8.0F, 4.0F, 566.0F, 74.0F},
    .left_end = 20.0F,
    .middle = {20.0F, 554.0F},
    .right_start = 554.0F,
    .paint = Paint::added};
constexpr Strip tag_top{.image = "booth_sort/02_title",
    .source = {0.0F, 0.0F, 204.0F, 12.0F},
    .left_end = 40.0F,
    .middle = {40.0F, 180.0F},
    .right_start = 186.0F,
    .scale = 1.3F};
constexpr Strip tag_face{.image = "booth_sort/02_title",
    .source = {0.0F, 12.0F, 204.0F, 37.0F},
    .left_end = 40.0F,
    .middle = {40.0F, 43.0F},
    .right_start = 196.0F,
    .scale = 1.3F};
constexpr Strip tag_foot{.image = "booth_sort/02_title",
    .source = {0.0F, 37.0F, 204.0F, 50.0F},
    .left_end = 76.0F,
    .middle = {76.0F, 196.0F},
    .right_start = 196.0F,
    .scale = 1.3F};

constexpr Strip pad_plate{.image = "booth_system/mew_ms_sel",
    .source = {0.0F, 0.0F, 166.0F, 67.0F},
    .left_end = 12.0F,
    .middle = {50.0F, 100.0F},
    .right_start = 154.0F,
    .scale = 1.3F};
constexpr Box pad_place{0.0F, -4.0F, 106.0F, 102.0F};
constexpr Box pad_words{9.5F, 5.5F, 96.5F, 92.5F};
constexpr Box pad_words_source{0.0F, 0.0F, 106.0F, 106.0F};
constexpr Box pad_light{10.0F, 6.0F, 96.0F, 92.0F};

constexpr Box tab_plate{0.0F, -10.0F, 250.0F, 77.0F};
constexpr Box tab_light{12.0F, -2.0F, 238.0F, 68.0F};
constexpr Box tab_words{33.0F, 15.0F, 221.0F, 55.0F};
constexpr Box tab_words_source{22.0F, 26.0F, 210.0F, 66.0F};
constexpr std::array tab_images{"icon_home", "icon_option", "icon_search", "icon_result"};

constexpr Box window_frame{17.0F, 93.0F, 483.0F, 435.0F};
constexpr Box window_small_print{165.3F, 418.2F, 344.5F, 429.4F};
constexpr Box plain_rim{70.0F, 232.0F, 100.0F, 240.0F};
constexpr Box window_inside{29.0F, 112.0F, 473.0F, 425.0F};
constexpr Box window_stripes{36.0F, 320.0F, 466.0F, 380.0F};
constexpr Box window_ring{140.0F, 112.0F, 360.0F, 332.0F};
constexpr Box window_tag_top{105.0F, 326.0F, 395.0F, 341.6F};
constexpr Box window_tag_face{105.0F, 341.6F, 395.0F, 374.0F};
constexpr Box window_tag_foot{105.0F, 374.0F, 395.0F, 391.0F};
constexpr Box stripes{0.0F, 0.0F, 430.0F, 60.0F};

constexpr Box window_turning_ring{106.0F, 78.0F, 314.0F, 286.0F};
constexpr Box icon_place{0.0F, -13.0F, 200.0F, 187.0F};
constexpr Box label_light{10.0F, 16.0F, 300.0F, 62.0F};

constexpr float bar_length = 1920.0F;
constexpr float bar_height = 116.0F;
constexpr Box bar_stripes{0.0F, 0.0F, 848.0F, 72.0F};
constexpr Box bar_edge{0.0F, 112.0F, 960.0F, 134.0F};
constexpr Box bar_edge_mirrored{bar_length, 112.0F, 960.0F, 134.0F};
constexpr Box lit_edge_upside_down{200.0F, 118.0F, 366.0F, 100.0F};

constexpr Box time_label{-9.0F, 4.0F, 126.0F, 37.0F};
constexpr Box time_digit{0.0F, -5.0F, 88.0F, 95.0F};

constexpr Channels dark{0.35F, 0.35F, 0.35F, 1.0F};

struct LevelLook {
    const char* words = nullptr;
    Box words_source;
    Box words_place;
    const char* plate = nullptr;
    Box plate_source;
};

constexpr std::array level_looks{
    LevelLook{.words = "booth_select/level_normal",
        .words_source = {18.5F, 67.0F, 101.5F, 88.0F},
        .words_place = {28.0F, 15.0F, 107.0F, 35.0F},
        .plate = "booth_select/fuda_dif_normal",
        .plate_source = {1.0F, 1.0F, 30.0F, 27.0F}},
    LevelLook{.words = "booth_select/level_hyper",
        .words_source = {1.0F, 66.0F, 117.0F, 88.0F},
        .words_place = {-3.0F, 14.0F, 107.0F, 35.0F},
        .plate = "booth_select/fuda_dif_hyper",
        .plate_source = {1.0F, 1.0F, 30.0F, 27.0F}},
    LevelLook{.words = "booth_select/level_expert",
        .words_source = {6.0F, 66.0F, 116.0F, 88.0F},
        .words_place = {2.0F, 14.0F, 107.0F, 35.0F},
        .plate = "booth_select/fuda_dif_expert",
        .plate_source = {1.0F, 1.0F, 30.0F, 27.0F}},
};
constexpr Box level_plate{114.0F, 5.0F, 160.0F, 45.0F};
constexpr Box level_margin{160.0F, 5.0F, 188.0F, 45.0F};
constexpr Channels unseen{0.0F, 0.0F, 0.0F, 0.0F};
constexpr Box level_tens{117.5F, 11.0F, 137.5F, 39.0F};
constexpr Box level_ones{135.5F, 11.0F, 155.5F, 39.0F};
constexpr Box jacket_face{0.0F, 0.0F, 300.0F, 300.0F};
constexpr Box jacket_logo{10.6F, 33.0F, 296.3F, 259.6F};

std::string time_digit_image(int digit)
{
    return std::format("booth_system/time_{:02}", digit);
}

std::string level_digit(int digit)
{
    return std::format("booth_select/suuji_{:02}", digit);
}

void theme_tabs(AssetLibrary& assets)
{
    for (const char* image : tab_images) {
        ImageParts tab = strip(button_plate, tab_plate);
        tab.push_back({.image = image,
            .place = centered_tab_words(image, tab_words),
            .source = tab_words_source,
            .paint = Paint::lettering});
        assets.compose_image(image, std::move(tab));
    }
    assets.compose_image("tab_current_wide", strip(plate_glow, tab_light));
}

void theme_home_buttons(AssetLibrary& assets)
{
    ImageParts button{
        {.image = "booth_modes/x_parts_mmain_bg", .place = window_inside},
        {.image = "booth_system/font_cover02", .place = window_stripes, .source = stripes, .color = dark},
        {.image = "booth_system/sel_fame01", .place = window_ring, .paint = Paint::added},
        {.image = "booth_modes/x_parts_mmain_window", .place = window_frame},
        {.image = "booth_modes/x_parts_mmain_window", .place = window_small_print, .source = plain_rim},
    };
    append(button, strip(tag_top, window_tag_top));
    append(button, strip(tag_face, window_tag_face));
    append(button, strip(tag_foot, window_tag_foot));
    assets.compose_image("panel_circle", std::move(button));
    assets.compose_image("panel_circle_glowline",
        {{.image = "booth_system/sel_ef03", .place = window_turning_ring, .paint = Paint::added}});
    for (const char* icon : {"gear_icon", "search_icon2"}) {
        assets.compose_image(icon, {{.image = icon, .place = icon_place}});
    }
    assets.compose_image("panel_circle_glowpane", {{.image = "booth_sort/bg_06", .place = label_light}});
}

ImageParts unbroken_bar()
{
    constexpr float scale = bar_height / bar_stripes.bottom;
    ImageParts bar;
    float left = 0.0F;
    while (left < bar_length) {
        const float right = std::min(left + bar_stripes.right * scale, bar_length);
        bar.push_back({.image = "booth_system/font_cover02",
            .place = {left, 0.0F, right, bar_height},
            .source = Box{0.0F, 0.0F, (right - left) / scale, bar_stripes.bottom},
            .color = dark});
        left = right;
    }
    for (const Box& edge : {bar_edge, bar_edge_mirrored}) {
        bar.push_back({.image = "booth_matching/cmn_sys_bg", .place = edge, .source = lit_edge_upside_down});
    }
    return bar;
}

void theme_top_bar(AssetLibrary& assets)
{
    ImageParts pad = strip(pad_plate, pad_place);
    pad.push_back({.image = "tenkey_mini", .place = pad_words, .source = pad_words_source, .paint = Paint::lettering});
    assets.compose_image("tenkey_mini", std::move(pad));
    assets.compose_image("tenkey_mini_current", strip(plate_glow, pad_light));
    assets.compose_image("bar_long_non", unbroken_bar());
    assets.compose_image("txt_time", {{.image = "booth_system/time_font", .place = time_label}});
    timer_digits::compose(assets, {.tens = time_digit, .ones = time_digit}, time_digit_image);
}

void theme_levels(AssetLibrary& assets)
{
    for (std::size_t chart = 0; chart < song_catalog::chart_count; ++chart) {
        const LevelLook& look = level_looks.at(chart);
        for (int level = 1; level <= song_catalog::highest_level; ++level) {
            assets.compose_image(dilemma::sub_screen::level_image(chart, level),
                {{.image = look.words, .place = look.words_place, .source = look.words_source},
                    {.image = look.words,
                        .place = look.words_place,
                        .source = look.words_source,
                        .paint = Paint::lettering},
                    {.image = look.words,
                        .place = look.words_place,
                        .source = look.words_source,
                        .paint = Paint::lettering},
                    {.image = look.plate, .place = level_margin, .source = look.plate_source, .color = unseen},
                    {.image = look.plate, .place = level_plate, .source = look.plate_source},
                    {.image = level_digit(level / units::decimal_base), .place = level_tens},
                    {.image = level_digit(level % units::decimal_base), .place = level_ones}});
        }
    }
}

void theme_blank_jacket(AssetLibrary& assets)
{
    assets.compose_image("blank_jacket",
        {{.image = "booth_modes/x_parts_mmain_bg", .place = jacket_face},
            {.image = "booth_system/font_cover02", .place = jacket_face, .source = stripes, .color = dark},
            {.image = "booth_title/logo_test", .place = jacket_logo}});
}

}

void apply(AssetLibrary& assets)
{
    theme_levels(assets);
    theme_blank_jacket(assets);
    theme_tabs(assets);
    theme_home_buttons(assets);
    theme_top_bar(assets);
}

}
