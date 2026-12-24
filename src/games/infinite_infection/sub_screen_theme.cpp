#include "games/infinite_infection/sub_screen_theme.h"

#include "core/units.h"
#include "games/infinite_infection/song_catalog.h"
#include "sub_screen/panel_pieces.h"
#include "sub_screen/picture.h"
#include "sub_screen/song.h"
#include "sub_screen/strip.h"
#include "sub_screen/timer_digits.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <utility>

namespace dilemma::infinite_infection::sub_screen_theme {

namespace {

using dilemma::afp_math::Channels;
using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Box;
using dilemma::sub_screen::centered_tab_words;
using dilemma::sub_screen::ImagePart;
using dilemma::sub_screen::ImageParts;
using dilemma::sub_screen::Paint;
using dilemma::sub_screen::Strip;
namespace timer_digits = dilemma::sub_screen::timer_digits;

constexpr Strip black_plate{.image = "infection_system/frame_insert",
    .source = {0.0F, 0.0F, 380.0F, 128.0F},
    .left_end = 45.0F,
    .middle = {45.0F, 335.0F},
    .right_start = 335.0F,
    .scale = 0.62F};
constexpr Strip magenta_glow{.image = "infection_system/select_01",
    .source = {0.0F, 0.0F, 250.0F, 72.0F},
    .left_end = 24.0F,
    .middle = {24.0F, 226.0F},
    .right_start = 226.0F,
    .scale = 1.1F,
    .paint = Paint::added};
constexpr Strip magenta_plate{.image = "infection_system/select_01",
    .source = {0.0F, 0.0F, 250.0F, 72.0F},
    .left_end = 24.0F,
    .middle = {24.0F, 226.0F},
    .right_start = 226.0F};

constexpr Box pad_plate{0.0F, 4.5F, 106.0F, 91.5F};
constexpr Box pad_light{4.0F, 8.5F, 102.0F, 87.5F};
constexpr Box pad_words{12.0F, 7.0F, 94.0F, 89.0F};
constexpr Box pad_words_source{0.0F, 0.0F, 106.0F, 106.0F};

constexpr Box tab_plate{0.0F, -12.0F, 250.0F, 75.0F};
constexpr Box tab_light{4.0F, -8.0F, 246.0F, 71.0F};
constexpr Box tab_words{33.0F, 13.0F, 221.0F, 53.0F};
constexpr Box tab_words_source{22.0F, 26.0F, 210.0F, 66.0F};
constexpr std::array tab_images{"icon_home", "icon_option", "icon_search", "icon_result"};

constexpr Box hexagon{52.0F, 38.0F, 448.0F, 494.0F};
constexpr Box hexagon_plate{35.5F, 172.0F, 459.5F, 356.0F};
constexpr Box icon_place{20.0F, 19.0F, 180.0F, 179.0F};
constexpr Box name_place{0.0F, -35.0F, 180.0F, -5.0F};
constexpr Box label_light{8.0F, -16.0F, 302.0F, 26.0F};

constexpr float screen_width = 1920.0F;
constexpr float bar_height = 116.0F;
constexpr float stripe_step = 19.545F;
constexpr float stripes_per_tile = 14.0F;
constexpr Box bar_stripes{44.0F, 0.0F, 44.0F + stripe_step* stripes_per_tile, 72.0F};
constexpr Channels bar_color{0.62F, 0.86F, 0.97F, 1.0F};
constexpr Box bar_light{0.0F, 0.0F, 619.0F, 34.0F};
constexpr Box bar_line{0.0F, 112.0F, screen_width, 146.0F};

constexpr Box time_label{-1.0F, 15.0F, 124.0F, 29.0F};
constexpr Box time_digit{0.0F, 1.0F, 88.0F, 92.0F};

constexpr Channels dimmed{0.3F, 0.3F, 0.34F, 1.0F};
constexpr float screen_height = 1080.0F;
constexpr Box whole_screen{0.0F, 0.0F, screen_width, screen_height};
constexpr Box honeycomb{0.0F, 190.0F, screen_width, 896.0F};
constexpr Box rails_source{0.0F, 412.0F, 360.0F, 817.0F};
constexpr Box rails_left{0.0F, 0.0F, 960.0F, screen_height};
constexpr Box rails_right{screen_width, 0.0F, 960.0F, screen_height};

constexpr std::array level_badges{
    "infection_station/moni_01nov",
    "infection_station/moni_02adv",
    "infection_station/moni_03exh",
    "infection_station/moni_04_inf",
};
constexpr Box level_badge{0.0F, 0.0F, 126.0F, 42.0F};
constexpr Box level_tens{68.55F, 6.9F, 89.55F, 34.2F};
constexpr Box level_ones{86.55F, 6.9F, 107.55F, 34.2F};
constexpr Box jacket_face{0.0F, 0.0F, 300.0F, 300.0F};

std::string time_digit_image(int digit)
{
    return std::format("infection_system/time_{}", digit);
}

std::string level_digit(int digit)
{
    return std::format("infection_station/num_{}", digit);
}

ImageParts turned(ImageParts parts)
{
    for (ImagePart& part : parts) {
        part.place = {screen_width - part.place.left, screen_height - part.place.top, screen_width - part.place.right,
            screen_height - part.place.bottom};
    }
    return parts;
}

void theme_background(AssetLibrary& assets)
{
    const ImageParts background{{.image = "infection_menu/bg", .place = whole_screen, .color = dimmed},
        {.image = "infection_menu/honeycome", .place = honeycomb, .color = dimmed},
        {.image = "infection_menu/select_bg", .place = rails_left, .source = rails_source, .color = dimmed},
        {.image = "infection_menu/select_bg", .place = rails_right, .source = rails_source, .color = dimmed}};
    assets.compose_image("bg_title/bg_smmain", turned(background));
    assets.compose_image("bg_smmain", background);
}

void theme_tabs(AssetLibrary& assets)
{
    for (const char* image : tab_images) {
        ImageParts tab = strip(black_plate, tab_plate);
        tab.push_back({.image = image,
            .place = centered_tab_words(image, tab_words),
            .source = tab_words_source,
            .paint = Paint::lettering});
        assets.compose_image(image, std::move(tab));
    }
    assets.compose_image("tab_current_wide", strip(magenta_glow, tab_light));
}

void theme_home_buttons(AssetLibrary& assets)
{
    assets.compose_image("panel_circle",
        {{.image = "infection_modes/big_base", .place = hexagon},
            {.image = "infection_modes/big_base_01", .place = hexagon_plate}});
    assets.compose_image("panel_circle_glowline", {});
    for (const char* icon : {"gear_icon", "search_icon2"}) {
        assets.compose_image(icon, {{.image = icon, .place = icon_place}});
    }
    for (const char* name : {"home_option", "search_music"}) {
        assets.compose_image(name, {{.image = name, .place = name_place, .paint = Paint::glowing}});
    }
    assets.compose_image("panel_circle_glowpane", strip(magenta_plate, label_light));
}

ImageParts unbroken_bar()
{
    constexpr float scale = bar_height / bar_stripes.bottom;
    constexpr float tile = (bar_stripes.right - bar_stripes.left) * scale;
    ImageParts bar;
    float left = 0.0F;
    while (left < screen_width) {
        const float right = std::min(left + tile, screen_width);
        bar.push_back({.image = "infection_station/pb_menu_frame_04",
            .place = {left, 0.0F, right, bar_height},
            .source = Box{bar_stripes.left, 0.0F, bar_stripes.left + (right - left) / scale, bar_stripes.bottom},
            .color = bar_color});
        left = right;
    }
    bar.push_back({.image = "infection_modes/eff_kirikae", .place = bar_line, .source = bar_light});
    return bar;
}

void theme_top_bar(AssetLibrary& assets)
{
    ImageParts pad = strip(black_plate, pad_plate);
    pad.push_back({.image = "tenkey_mini", .place = pad_words, .source = pad_words_source, .paint = Paint::lettering});
    assets.compose_image("tenkey_mini", std::move(pad));
    assets.compose_image("tenkey_mini_current", strip(magenta_glow, pad_light));
    assets.compose_image("bar_long_non", unbroken_bar());
    assets.compose_image("txt_time", {{.image = "infection_system/time_text", .place = time_label}});
    timer_digits::compose(assets, {.tens = time_digit, .ones = time_digit}, time_digit_image);
}

void theme_levels(AssetLibrary& assets)
{
    for (std::size_t chart = 0; chart < level_badges.size(); ++chart) {
        for (int level = 1; level <= song_catalog::highest_level; ++level) {
            assets.compose_image(dilemma::sub_screen::level_image(chart, level),
                {{.image = level_badges.at(chart), .place = level_badge},
                    {.image = level_digit(level / units::decimal_base), .place = level_tens},
                    {.image = level_digit(level % units::decimal_base), .place = level_ones}});
        }
    }
}

}

void apply(AssetLibrary& assets)
{
    theme_background(assets);
    theme_levels(assets);
    assets.compose_image("blank_jacket", {{.image = "infection_matching/lo_jak_eff", .place = jacket_face}});
    theme_tabs(assets);
    theme_home_buttons(assets);
    theme_top_bar(assets);
}

}
