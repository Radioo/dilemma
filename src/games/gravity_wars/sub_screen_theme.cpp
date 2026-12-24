#include "games/gravity_wars/sub_screen_theme.h"

#include "core/units.h"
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

namespace dilemma::gravity_wars::sub_screen_theme {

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

constexpr Strip hexagon_plate{.image = "gravity_system/head_e_03",
    .source = {0.0F, 0.0F, 370.0F, 130.0F},
    .left_end = 112.0F,
    .middle = {118.0F, 250.0F},
    .right_start = 258.0F,
    .scale = 0.67F};
constexpr Strip small_plate{.image = "gravity_system/head_e_03",
    .source = {0.0F, 0.0F, 370.0F, 130.0F},
    .left_end = 52.0F,
    .middle = {60.0F, 100.0F},
    .right_start = 318.0F,
    .scale = 0.67F};
constexpr Strip orange_glow{.image = "gravity_select/ratesel_select2",
    .source = {0.0F, 0.0F, 286.0F, 70.0F},
    .left_end = 68.0F,
    .middle = {70.0F, 216.0F},
    .right_start = 218.0F,
    .paint = Paint::added};
constexpr Strip small_glow{.image = "gravity_select/ratesel_select2",
    .source = {0.0F, 0.0F, 286.0F, 70.0F},
    .left_end = 34.0F,
    .middle = {80.0F, 200.0F},
    .right_start = 252.0F,
    .paint = Paint::added};
constexpr Strip gold_plate{.image = "gravity_select/sort_shikaku",
    .source = {0.0F, 0.0F, 288.0F, 60.0F},
    .left_end = 32.0F,
    .middle = {34.0F, 254.0F},
    .right_start = 256.0F};

constexpr Box pad_plate{0.0F, 4.5F, 106.0F, 91.5F};
constexpr Box pad_face{34.84F, 9.5F, 71.16F, 86.5F};
constexpr Box pad_colors{52.0F, 40.0F, 318.0F, 90.0F};
constexpr Box pad_light{4.0F, 8.5F, 102.0F, 87.5F};
constexpr Box pad_words{12.0F, 7.0F, 94.0F, 89.0F};
constexpr Box pad_words_source{0.0F, 0.0F, 106.0F, 106.0F};

constexpr Box tab_plate{0.0F, -12.0F, 250.0F, 75.0F};
constexpr Box tab_light{4.0F, -8.0F, 246.0F, 71.0F};
constexpr Box tab_words{33.0F, 13.0F, 221.0F, 53.0F};
constexpr Box tab_words_source{22.0F, 26.0F, 210.0F, 66.0F};
constexpr std::array tab_images{"icon_home", "icon_option", "icon_search", "icon_result"};

constexpr Box diamond{18.0F, 32.0F, 482.0F, 500.0F};
constexpr Box label_plate{44.0F, 190.0F, 456.0F, 338.0F};
constexpr Box turning_frame{-28.0F, -12.0F, 444.0F, 460.0F};
constexpr Box lit_edge{-22.0F, -8.0F, 442.0F, 460.0F};
constexpr Channels orange{1.0F, 0.58F, 0.12F, 1.0F};
constexpr Box icon_place{20.0F, 52.0F, 180.0F, 212.0F};
constexpr Box name_place{0.0F, 14.0F, 180.0F, 44.0F};
constexpr Box label_light{50.0F, 30.0F, 260.0F, 76.0F};

constexpr float screen_width = 1920.0F;
constexpr float screen_height = 1080.0F;
constexpr float stripe_step = 19.545F;
constexpr float stripes_per_tile = 14.0F;
constexpr Box bar_stripes{44.0F, 0.0F, 44.0F + stripe_step* stripes_per_tile, 46.0F};
constexpr Box bar_edge{40.0F, 46.0F, 469.0F, 50.0F};
constexpr float stripes_height = 110.0F;
constexpr float bar_height = 116.0F;
constexpr Channels edge_color{1.0F, 0.72F, 0.15F, 1.0F};

constexpr Box time_label{4.0F, 43.5F, 116.0F, 62.5F};
constexpr Box time_tens{39.5F, 37.0F, 77.5F, 123.0F};
constexpr Box time_ones{0.5F, 37.0F, 38.5F, 123.0F};
constexpr Box time_diamond{-89.0F, -8.0F, 87.0F, 168.0F};

constexpr Box whole_screen{0.0F, 0.0F, screen_width, screen_height};
constexpr Box gradient{120.0F, 6.0F, 480.0F, 170.0F};
constexpr Channels dimmed_gradient{0.6F, 0.6F, 0.6F, 1.0F};
constexpr Box stars{15.0F, 300.0F, 655.0F, 828.0F};
constexpr Channels dimmed_stars{0.55F, 0.55F, 0.55F, 1.0F};
constexpr Box side_panel{1.0F, 1.0F, 360.0F, 1276.0F};
constexpr Channels dimmed_panel{0.8F, 0.8F, 0.8F, 1.0F};
constexpr float panel_width = 305.0F;
constexpr float panel_edge_width = 4.0F;
constexpr Box plain_edge{100.0F, 47.0F, 104.0F, 49.0F};
constexpr Channels panel_edge_color{0.75F, 0.54F, 0.11F, 1.0F};

constexpr std::array level_badges{
    "gravity_station/moni_01nov",
    "gravity_station/moni_02adv",
    "gravity_station/moni_03exh",
    "gravity_station/moni_04_inf",
    "gravity_station/moni_04_grv",
};
constexpr int highest_level = 16;
constexpr Box level_badge{0.0F, 0.0F, 126.0F, 42.0F};
constexpr Box level_tens{68.55F, 6.9F, 89.55F, 34.2F};
constexpr Box level_ones{86.55F, 6.9F, 107.55F, 34.2F};
constexpr Box jacket_face{0.0F, 0.0F, 300.0F, 300.0F};

std::string time_digit_image(int digit)
{
    return std::format("gravity_system/time_{}", digit);
}

std::string level_digit(int digit)
{
    return std::format("gravity_station/num_{}", digit);
}

ImageParts turned(ImageParts parts)
{
    for (ImagePart& part : parts) {
        part.place = {screen_width - part.place.left, screen_height - part.place.top, screen_width - part.place.right,
            screen_height - part.place.bottom};
    }
    return parts;
}

void add_side_panel(ImageParts& parts, float outer, float inward)
{
    const float inner = outer + panel_width * inward;
    parts.push_back({.image = "gravity_title/3_bg_i_eab",
        .place = {outer, 0.0F, inner, screen_height},
        .source = side_panel,
        .color = dimmed_panel});
    parts.push_back({.image = "gravity_station/pb_menu_frame_04",
        .place = {inner - panel_edge_width * inward, 0.0F, inner, screen_height},
        .source = plain_edge,
        .color = panel_edge_color});
}

void theme_background(AssetLibrary& assets)
{
    ImageParts background{
        {.image = "gravity_station/com_12", .place = whole_screen, .source = gradient, .color = dimmed_gradient},
        {.image = "gravity_title/3_eff_star_i_eab",
            .place = {panel_width, 0.0F, screen_width - panel_width, screen_height},
            .source = stars,
            .color = dimmed_stars,
            .paint = Paint::added}};
    add_side_panel(background, 0.0F, 1.0F);
    add_side_panel(background, screen_width, -1.0F);
    assets.compose_image("bg_title/bg_smmain", turned(background));
    assets.compose_image("bg_smmain", background);
}

void theme_tabs(AssetLibrary& assets)
{
    for (const char* image : tab_images) {
        ImageParts tab = strip(hexagon_plate, tab_plate);
        tab.push_back({.image = image,
            .place = centered_tab_words(image, tab_words),
            .source = tab_words_source,
            .paint = Paint::lettering});
        assets.compose_image(image, std::move(tab));
    }
    assets.compose_image("tab_current_wide", strip(orange_glow, tab_light));
}

void theme_home_buttons(AssetLibrary& assets)
{
    assets.compose_image("panel_circle",
        {{.image = "gravity_modes/bg_eff_01", .place = diamond},
            {.image = "gravity_system/head_in_07", .place = label_plate}});
    assets.compose_image("panel_circle_glowline",
        {{.image = "gravity_modes/bg_eff_01", .place = lit_edge, .color = orange, .paint = Paint::lettering},
            {.image = "gravity_modes/cursor_01_i_eab", .place = turning_frame}});
    for (const char* icon : {"gear_icon", "search_icon2"}) {
        assets.compose_image(icon, {{.image = icon, .place = icon_place}});
    }
    for (const char* name : {"home_option", "search_music"}) {
        assets.compose_image(name, {{.image = name, .place = name_place}});
    }
    assets.compose_image("panel_circle_glowpane", strip(gold_plate, label_light));
}

ImageParts unbroken_bar()
{
    constexpr float scale = stripes_height / bar_stripes.bottom;
    constexpr float tile = (bar_stripes.right - bar_stripes.left) * scale;
    ImageParts bar;
    float left = 0.0F;
    while (left < screen_width) {
        const float right = std::min(left + tile, screen_width);
        bar.push_back({.image = "gravity_station/pb_menu_frame_04",
            .place = {left, 0.0F, right, stripes_height},
            .source = Box{bar_stripes.left, 0.0F, bar_stripes.left + (right - left) / scale, bar_stripes.bottom}});
        left = right;
    }
    bar.push_back({.image = "gravity_station/pb_menu_frame_04",
        .place = {0.0F, stripes_height, screen_width, bar_height},
        .source = bar_edge,
        .color = edge_color});
    return bar;
}

void theme_top_bar(AssetLibrary& assets)
{
    ImageParts pad = strip(small_plate, pad_plate);
    pad.push_back({.image = "gravity_system/head_e_03", .place = pad_face, .source = pad_colors});
    pad.push_back({.image = "tenkey_mini", .place = pad_words, .source = pad_words_source, .paint = Paint::lettering});
    assets.compose_image("tenkey_mini", std::move(pad));
    assets.compose_image("tenkey_mini_current", strip(small_glow, pad_light));
    assets.compose_image("bar_long_non", unbroken_bar());
    assets.compose_image("txt_time", {{.image = "gravity_system/time_text", .place = time_label}});
    timer_digits::compose(assets,
        {.tens = time_tens,
            .ones = time_ones,
            .plate = {{.image = "gravity_system/cover_parts03", .place = time_diamond}}},
        time_digit_image);
}

void theme_levels(AssetLibrary& assets)
{
    for (std::size_t chart = 0; chart < level_badges.size(); ++chart) {
        for (int level = 1; level <= highest_level; ++level) {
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
    assets.compose_image("blank_jacket", {{.image = "gravity_station/jk_dummy", .place = jacket_face}});
    theme_tabs(assets);
    theme_home_buttons(assets);
    theme_top_bar(assets);
}

}
