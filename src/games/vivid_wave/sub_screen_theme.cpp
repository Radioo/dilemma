#include "games/vivid_wave/sub_screen_theme.h"

#include "core/units.h"
#include "sub_screen/picture.h"
#include "sub_screen/song.h"
#include "sub_screen/strip.h"
#include "sub_screen/timer_digits.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::vivid_wave::sub_screen_theme {

namespace {

using dilemma::afp_math::Channels;
using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Box;
using dilemma::sub_screen::ImagePart;
using dilemma::sub_screen::ImageParts;
using dilemma::sub_screen::Paint;
using dilemma::sub_screen::Point;
using dilemma::sub_screen::Strip;
namespace timer_digits = dilemma::sub_screen::timer_digits;

constexpr float screen_width = 1920.0F;
constexpr float screen_height = 1080.0F;

constexpr Channels pink{0.94F, 0.255F, 0.5F, 1.0F};
constexpr Channels black{0.0F, 0.0F, 0.0F, 1.0F};

constexpr Strip plate{.image = "vivid_select/5_op_main_win01b",
    .source = {0.0F, 0.0F, 408.0F, 72.0F},
    .left_end = 104.0F,
    .middle = {104.0F, 104.4F},
    .right_start = 304.0F,
    .scale = 1.2F};
constexpr Strip small_plate{.image = "vivid_select/5_op_main_win01c",
    .source = {0.0F, 0.0F, 200.0F, 72.0F},
    .left_end = 44.0F,
    .middle = {44.0F, 44.1F},
    .right_start = 155.7F,
    .scale = 1.2F};
constexpr Strip plate_light{.image = "vivid_select/5_op_main_win02b",
    .source = {0.0F, 0.0F, 226.0F, 58.0F},
    .left_end = 70.0F,
    .middle = {80.0F, 120.0F},
    .right_start = 180.0F,
    .scale = 1.4F};
constexpr Strip small_light{.image = "vivid_select/5_local_back_02b",
    .source = {0.0F, 0.0F, 590.0F, 60.0F},
    .left_end = 34.0F,
    .middle = {80.0F, 500.0F},
    .right_start = 556.0F,
    .scale = 1.4F};

constexpr Box pad_plate{0.0F, 4.5F, 106.0F, 91.5F};
constexpr Box pad_light{2.0F, 3.0F, 104.0F, 92.0F};
constexpr Box pad_words{12.0F, 7.0F, 94.0F, 89.0F};
constexpr Box pad_words_source{0.0F, 0.0F, 106.0F, 106.0F};
constexpr Box tab_plate{0.0F, -12.0F, 250.0F, 75.0F};
constexpr Box tab_words{64.0F, 13.4F, 229.4F, 48.6F};
constexpr Box tab_words_source{22.0F, 26.0F, 210.0F, 66.0F};
constexpr std::array tab_images{"icon_home", "icon_option", "icon_search", "icon_result"};

constexpr Box stripes{50.0F, 30.0F, 635.0F, 660.0F};
constexpr float stripes_width = 585.0F;
constexpr float stripes_height = 630.0F;
constexpr std::array sign_tiles{"vivid_title/bg_icon_white_01", "vivid_title/bg_icon_white_02"};
constexpr float signs_size = 1000.0F;
constexpr float signs_period = 1026.0F;
constexpr std::array sign_rows{98.0F, -938.0F};
constexpr Channels faint{1.0F, 1.0F, 1.0F, 0.2F};

constexpr Box panel_face{16.0F, 16.0F, 316.0F, 316.0F};
constexpr float panel_half = 210.0F;
constexpr Box frame_face{0.0F, 0.0F, 298.0F, 298.0F};
constexpr float frame_half = 211.4F;
constexpr Point button_middle{250.0F, 250.0F};
constexpr Point light_middle{155.0F, -64.0F};
constexpr Box icon_place{-45.0F, -70.0F, 245.0F, 220.0F};
constexpr Box name_place{-45.0F, -8.5F, 225.0F, 36.5F};

constexpr float face_height = 110.0F;
constexpr float bar_height = 116.0F;
constexpr Box plain_face{500.0F, 235.0F, 560.0F, 239.0F};
constexpr Box rising_stripes{73.0F, 0.0F, 1051.0F, 56.0F};
constexpr Strip edge{.image = "vivid_system/top_parts_01a",
    .source = {500.0F, 21.0F, 864.0F, 25.0F},
    .left_end = 510.0F,
    .middle = {520.0F, 700.0F},
    .right_start = 830.0F};
constexpr Box mint_edge{860.0F, 21.0F, 900.0F, 25.0F};
constexpr float edge_turn = 1400.0F;

constexpr Box time_tens{32.0F, 4.0F, 82.0F, 89.0F};
constexpr Box time_ones{2.0F, 4.0F, 52.0F, 89.0F};

constexpr std::array level_badges{
    "vivid_event/moni_01_nov",
    "vivid_event/moni_02_adv",
    "vivid_event/moni_03_exh",
    "vivid_event/moni_04_inf",
    "vivid_event/moni_04_grv",
    "vivid_event/moni_04_hvn",
    "vivid_event/moni_04_max",
    "vivid_event/moni_04_vvd",
};
constexpr int highest_level = 20;
constexpr Box level_badge{1.0F, 3.0F, 125.0F, 39.0F};
constexpr Box badge_face{0.0F, 0.0F, 94.0F, 36.0F};
constexpr float badge_words_end = 50.0F;
constexpr float badge_end = 62.0F;
constexpr Box level_tens{64.0F, 8.0F, 88.0F, 34.0F};
constexpr Box level_ones{85.0F, 8.0F, 109.0F, 34.0F};
constexpr Box jacket_face{0.0F, 0.0F, 300.0F, 300.0F};

ImageParts colored(ImageParts parts, const Channels& color)
{
    for (ImagePart& part : parts) {
        part.color = color;
    }
    return parts;
}

ImageParts half_turned(ImageParts parts)
{
    for (ImagePart& part : parts) {
        part.place = {screen_width - part.place.left, screen_height - part.place.top, screen_width - part.place.right,
            screen_height - part.place.bottom};
    }
    return parts;
}

ImageParts mirrored(ImageParts parts)
{
    for (ImagePart& part : parts) {
        part.place.left = screen_width - part.place.left;
        part.place.right = screen_width - part.place.right;
    }
    return parts;
}

ImageParts lit(ImageParts parts)
{
    for (ImagePart& part : parts) {
        part.paint = Paint::added;
    }
    return parts;
}

std::vector<float> starts(float length, float step)
{
    std::vector<float> starts(static_cast<std::size_t>(std::ceil(length / step)));
    for (std::size_t index = 0; index < starts.size(); ++index) {
        starts[index] = static_cast<float>(index) * step;
    }
    return starts;
}

ImageParts striped_floor()
{
    ImageParts floor;
    for (const float top : starts(screen_height, stripes_height)) {
        for (const float left : starts(screen_width, stripes_width)) {
            floor.push_back({.image = "vivid_tutorial/tu_frame_a1",
                .place = {left, top, left + stripes_width, top + stripes_height},
                .source = stripes});
        }
    }
    return floor;
}

ImageParts signs_at(float left, float top)
{
    ImageParts signs;
    for (const char* tile : sign_tiles) {
        signs.push_back({.image = tile, .place = {left, top, left + signs_size, top + signs_size}, .color = faint});
    }
    return signs;
}

ImageParts signs()
{
    ImageParts signs;
    for (const float top : sign_rows) {
        for (const float left : starts(screen_width, signs_period)) {
            append(signs, signs_at(left, top));
        }
    }
    return signs;
}

void theme_background(AssetLibrary& assets)
{
    ImageParts background = striped_floor();
    append(background, signs());
    assets.compose_image("bg_title/bg_smmain", half_turned(background));
    assets.compose_image("bg_smmain", background);
}

void theme_tabs(AssetLibrary& assets)
{
    for (const char* image : tab_images) {
        ImageParts tab = strip(plate, tab_plate);
        tab.push_back({.image = image, .place = tab_words, .source = tab_words_source, .paint = Paint::lettering});
        assets.compose_image(image, std::move(tab));
    }
    assets.compose_image("tab_current_wide", lit(strip(plate_light, tab_plate)));
}

Box square_at(const Point& middle, float half)
{
    return {middle.x - half, middle.y - half, middle.x + half, middle.y + half};
}

void theme_home_buttons(AssetLibrary& assets)
{
    constexpr const char* panel = "vivid_credit/mc_p_base_none_i_eab";
    assets.compose_image("panel_circle",
        {{.image = panel, .place = square_at(button_middle, panel_half), .source = panel_face},
            {.image = "vivid_credit/panel_in_02",
                .place = square_at(button_middle, frame_half),
                .source = frame_face}});
    assets.compose_image("panel_circle_glowpane",
        {{.image = panel,
            .place = square_at(light_middle, panel_half),
            .source = panel_face,
            .color = pink,
            .paint = Paint::glowing}});
    assets.compose_image("panel_circle_glowline", {});
    for (const char* icon : {"gear_icon", "search_icon2"}) {
        assets.compose_image(icon, {{.image = icon, .place = icon_place, .paint = Paint::lettering}});
    }
    for (const char* name : {"home_option", "search_music"}) {
        assets.compose_image(name, {{.image = name, .place = name_place, .paint = Paint::glowing}});
    }
}

std::string time_digit_image(int digit)
{
    return std::format("vivid_system/time_{}_i_eab", digit);
}

ImageParts top_bar()
{
    ImageParts bar{{.image = "vivid_system/cover",
                       .place = {0.0F, 0.0F, screen_width, bar_height},
                       .source = plain_face,
                       .color = black},
        {.image = "vivid_system/cover_parts01_5_i_eab",
            .place = {0.0F, 0.0F, screen_width, face_height},
            .source = rising_stripes}};
    append(bar, strip(edge, {0.0F, face_height, edge_turn, bar_height}));
    bar.push_back({.image = "vivid_system/top_parts_01a",
        .place = {edge_turn, face_height, screen_width, bar_height},
        .source = mint_edge});
    return mirrored(std::move(bar));
}

void theme_top_bar(AssetLibrary& assets)
{
    ImageParts pad = strip(small_plate, pad_plate);
    pad.push_back({.image = "tenkey_mini", .place = pad_words, .source = pad_words_source, .paint = Paint::lettering});
    assets.compose_image("tenkey_mini", std::move(pad));
    assets.compose_image("tenkey_mini_current", colored(lit(strip(small_light, pad_light)), pink));
    assets.compose_image("bar_long_non", top_bar());
    timer_digits::compose(assets, {.tens = time_tens, .ones = time_ones}, time_digit_image);
}

std::string level_digit(int digit)
{
    return std::format("vivid_select/ms_diff_num_s{}", digit);
}

ImageParts badge(const char* image)
{
    return strip({.image = image,
                     .source = badge_face,
                     .left_end = badge_words_end,
                     .middle = {badge_words_end, badge_end},
                     .right_start = badge_end},
        level_badge);
}

void theme_levels(AssetLibrary& assets)
{
    for (std::size_t kind = 0; kind < level_badges.size(); ++kind) {
        for (int level = 1; level <= highest_level; ++level) {
            ImageParts parts = badge(level_badges.at(kind));
            parts.push_back({.image = level_digit(level / units::decimal_base), .place = level_tens});
            parts.push_back({.image = level_digit(level % units::decimal_base), .place = level_ones});
            assets.compose_image(dilemma::sub_screen::level_image(kind, level), std::move(parts));
        }
    }
}

}

void apply(AssetLibrary& assets)
{
    theme_background(assets);
    theme_levels(assets);
    assets.compose_image("blank_jacket", {{.image = "vivid_matching/lo_jak_eff", .place = jacket_face}});
    theme_tabs(assets);
    theme_home_buttons(assets);
    theme_top_bar(assets);
}

}
