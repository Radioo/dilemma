#include "games/gravity_wars/heavenly_sub_screen_theme.h"

#include "core/units.h"
#include "sub_screen/panel_pieces.h"
#include "sub_screen/picture.h"
#include "sub_screen/song.h"
#include "sub_screen/strip.h"
#include "sub_screen/timer_digits.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace dilemma::gravity_wars::heavenly_sub_screen_theme {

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

constexpr float screen_width = 1920.0F;
constexpr float screen_height = 1080.0F;
constexpr Box whole_screen{0.0F, 0.0F, screen_width, screen_height};

constexpr Channels navy{0.04F, 0.16F, 0.45F, 1.0F};
constexpr Channels cyan_light{0.35F, 0.9F, 1.0F, 1.0F};
constexpr Channels plate_light{0.1F, 0.45F, 0.6F, 1.0F};

constexpr Strip plate_frame{.image = "heavenly_tutorial/frame_siji_button",
    .source = {0.0F, 8.0F, 600.0F, 149.0F},
    .left_end = 100.0F,
    .middle = {120.0F, 480.0F},
    .right_start = 500.0F,
    .scale = 0.617F};
constexpr Strip small_frame{.image = "heavenly_tutorial/frame_siji_button",
    .source = {0.0F, 8.0F, 600.0F, 149.0F},
    .left_end = 70.0F,
    .middle = {120.0F, 480.0F},
    .right_start = 530.0F,
    .scale = 0.617F};
constexpr Strip plate_face{.image = "heavenly_result/small_win02",
    .source = {14.0F, 0.0F, 340.0F, 136.0F},
    .left_end = 90.0F,
    .middle = {92.0F, 160.0F},
    .right_start = 250.0F,
    .scale = 0.6F};
constexpr Strip small_face{.image = "heavenly_result/small_win02",
    .source = {14.0F, 0.0F, 340.0F, 136.0F},
    .left_end = 74.0F,
    .middle = {100.0F, 140.0F},
    .right_start = 280.0F,
    .scale = 0.6F};

constexpr Box pad_plate{0.0F, 4.5F, 106.0F, 91.5F};
constexpr Box pad_face{6.0F, 9.5F, 100.0F, 86.5F};
constexpr Box pad_words{21.0F, 16.0F, 85.0F, 80.0F};
constexpr Box pad_words_source{0.0F, 0.0F, 106.0F, 106.0F};

constexpr Box tab_plate{0.0F, -12.0F, 250.0F, 75.0F};
constexpr Box tab_face{6.0F, -7.0F, 244.0F, 70.0F};
constexpr Box tab_words{34.0F, 13.0F, 222.0F, 53.0F};
constexpr Box tab_words_source{22.0F, 26.0F, 210.0F, 66.0F};
constexpr std::array tab_images{"icon_home", "icon_option", "icon_search", "icon_result"};

constexpr Channels faint_white{0.75F, 0.95F, 1.0F, 0.22F};
constexpr Box wheel{402.0F, 48.0F, 1518.0F, 1147.0F};
constexpr Box wheel_source{1.0F, 1.0F, 908.0F, 894.0F};
constexpr Channels dimmed{0.8F, 0.8F, 0.8F, 1.0F};

constexpr Strip label{.image = "heavenly_result/bonus_day_012",
    .source = {-1.0F, 0.0F, 519.0F, 60.0F},
    .left_end = 110.0F,
    .middle = {120.0F, 400.0F},
    .right_start = 428.0F,
    .scale = 1.03F};
constexpr Box label_end{-1.0F, 0.0F, 20.0F, 60.0F};
constexpr float label_end_width = 21.63F;
constexpr float button_middle = 250.0F;
constexpr float glass_radius = 194.0F;
constexpr int glass_band_count = 96;
constexpr float glass_band_height = 4.0F;
constexpr float glass_source_middle = 161.0F;
constexpr float glass_scale = 1.28F;
constexpr float dark_center_reach = 122.0F;
constexpr Box glass_column{151.0F, 0.0F, 171.0F, 0.0F};
constexpr Box glass_column_beside_dark_center{46.0F, 0.0F, 58.0F, 0.0F};
constexpr Box ring{7.0F, 7.0F, 493.0F, 493.0F};
constexpr Box label_plate{85.0F, 324.0F, 415.0F, 386.0F};
constexpr Box turning_frame{-40.0F, -40.0F, 460.0F, 460.0F};
constexpr Box icon_place{10.0F, -26.0F, 190.0F, 154.0F};
constexpr Box label_light{-10.0F, 10.0F, 320.0F, 72.0F};

constexpr float face_height = 110.0F;
constexpr float bar_height = 116.0F;
constexpr Box bar_face{190.0F, 14.0F, 530.0F, 60.0F};
constexpr Box circuits_source{0.0F, 0.0F, 488.0F, 138.0F};
constexpr float circuits_width = 390.0F;
constexpr float circuits_step = 320.0F;
constexpr int circuits_tiles = 7;
constexpr Channels faint_circuits{1.0F, 1.0F, 1.0F, 0.35F};
constexpr Box edge_source{100.0F, 40.0F, 200.0F, 90.0F};

constexpr Box time_digit{4.0F, 14.0F, 84.0F, 78.0F};

constexpr std::string_view smudged_badge = "heavenly_card/moni_04_max_cd";
constexpr std::array<std::string_view, 7> level_badges{
    "heavenly_card/moni_01_nov_cd",
    "heavenly_card/moni_02_adv_cd",
    "heavenly_card/moni_03_exh_cd",
    "heavenly_card/moni_04_inf_cd",
    "heavenly_card/moni_04_grv_cd",
    "heavenly_card/moni_04_hvn_cd",
    "heavenly_card/moni_04_max_cd",
};
constexpr int highest_level = 20;
constexpr Box level_badge{1.0F, 3.0F, 125.0F, 39.0F};
constexpr const char* clean_badge = "heavenly_card/moni_04_hvn_cd";
constexpr Channels silver{0.65F, 0.75F, 0.83F, 1.0F};
constexpr Box left_end_source{0.0F, 0.0F, 11.0F, 36.0F};
constexpr Box left_end{0.0F, 3.0F, 11.0F, 39.0F};
constexpr Box badge_middle_source{10.0F, 1.0F, 111.0F, 36.0F};
constexpr Box badge_middle{11.0F, 4.0F, 112.0F, 39.0F};
constexpr Box right_end_source{112.0F, 0.0F, 124.0F, 36.0F};
constexpr Box right_end{112.0F, 3.0F, 124.0F, 39.0F};
constexpr Box level_tens{70.0F, 10.0F, 90.0F, 32.0F};
constexpr Box level_ones{88.0F, 10.0F, 108.0F, 32.0F};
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

void theme_background(AssetLibrary& assets)
{
    const ImageParts background{
        {.image = "heavenly_matching/bg_01_i_eab",
            .place = whole_screen,
            .source = Box{40.0F, 260.0F, 310.0F, 800.0F},
            .color = dimmed},
        {.image = "heavenly_matching/4gs_komawa_i_eab", .place = wheel, .source = wheel_source, .color = faint_white},
    };
    assets.compose_image("bg_title/bg_smmain", half_turned(background));
    assets.compose_image("bg_smmain", background);
}

ImageParts lit(ImageParts parts, const Channels& color)
{
    for (ImagePart& part : parts) {
        part.color = color;
        part.paint = Paint::added;
    }
    return parts;
}

ImageParts framed(const Strip& face, const Box& face_place, const Strip& frame, const Box& frame_place)
{
    ImageParts plate = colored(strip(face, face_place), navy);
    append(plate, strip(frame, frame_place));
    return plate;
}

void theme_tabs(AssetLibrary& assets)
{
    for (const char* image : tab_images) {
        ImageParts tab = framed(plate_face, tab_face, plate_frame, tab_plate);
        tab.push_back({.image = image,
            .place = centered_tab_words(image, tab_words),
            .source = tab_words_source,
            .paint = Paint::lettering});
        assets.compose_image(image, std::move(tab));
    }
    assets.compose_image("tab_current_wide", lit(strip(plate_face, tab_face), plate_light));
}

ImageParts evenly_lit_glass()
{
    ImageParts bands;
    for (int band = 0; band < glass_band_count; ++band) {
        const float middle
            = (static_cast<float>(band) - static_cast<float>(glass_band_count - 1) * units::half) * glass_band_height;
        const float reach = std::sqrt(glass_radius * glass_radius - middle * middle);
        const float top = middle - glass_band_height * units::half;
        const float bottom = middle + glass_band_height * units::half;
        Box source = std::abs(middle) < dark_center_reach ? glass_column_beside_dark_center : glass_column;
        source.top = glass_source_middle + top / glass_scale;
        source.bottom = glass_source_middle + bottom / glass_scale;
        bands.push_back({.image = "heavenly_grade/bg_r04",
            .place = {button_middle - reach, button_middle + top, button_middle + reach, button_middle + bottom},
            .source = source});
    }
    return bands;
}

ImageParts rounded_label(const Box& place)
{
    const float end = place.right - label_end_width;
    ImageParts parts = strip(label, {place.left, place.top, end, place.bottom});
    parts.push_back({.image = label.image, .place = {place.right, place.top, end, place.bottom}, .source = label_end});
    return parts;
}

void theme_home_buttons(AssetLibrary& assets)
{
    ImageParts button = evenly_lit_glass();
    button.push_back({.image = "heavenly_grade/bg_r02", .place = ring});
    append(button, rounded_label(label_plate));
    assets.compose_image("panel_circle", std::move(button));
    assets.compose_image("panel_circle_glowline", {{.image = "heavenly_skill/cursor_02", .place = turning_frame}});
    for (const char* icon : {"gear_icon", "search_icon2"}) {
        assets.compose_image(icon, {{.image = icon, .place = icon_place}});
    }
    assets.compose_image("panel_circle_glowpane", colored(rounded_label(label_light), cyan_light));
}

std::string time_digit_image(int digit)
{
    return std::format("heavenly_system/time_{}", digit);
}

ImageParts top_bar()
{
    ImageParts bar{
        {.image = "heavenly_grade/hantei_bg", .place = {0.0F, 0.0F, screen_width, face_height}, .source = bar_face}};
    for (int tile = 0; tile < circuits_tiles; ++tile) {
        const float left = circuits_step * (static_cast<float>(tile) - units::half);
        bar.push_back({.image = "heavenly_result/circle_kairo_1",
            .place = {left, 0.0F, left + circuits_width, face_height},
            .source = circuits_source,
            .color = faint_circuits});
    }
    bar.push_back({.image = "heavenly_result/small_win02",
        .place = {0.0F, face_height, screen_width, bar_height},
        .source = edge_source,
        .color = cyan_light});
    return bar;
}

void theme_top_bar(AssetLibrary& assets)
{
    ImageParts pad = framed(small_face, pad_face, small_frame, pad_plate);
    pad.push_back({.image = "tenkey_mini", .place = pad_words, .source = pad_words_source, .paint = Paint::lettering});
    assets.compose_image("tenkey_mini", std::move(pad));
    assets.compose_image("tenkey_mini_current", lit(strip(small_face, pad_face), plate_light));
    assets.compose_image("bar_long_non", top_bar());
    timer_digits::compose(assets, {.tens = time_digit, .ones = time_digit}, time_digit_image);
}

std::string level_digit(int digit)
{
    return std::format("heavenly_card/ms_diff_num_s{}", digit);
}

ImageParts badge_of(std::string_view image)
{
    if (image != smudged_badge) {
        return {{.image = std::string(image), .place = level_badge}};
    }
    return {
        {.image = clean_badge, .place = left_end, .source = left_end_source, .color = silver, .paint = Paint::greyed},
        {.image = std::string(image), .place = badge_middle, .source = badge_middle_source},
        {.image = clean_badge,
            .place = right_end,
            .source = right_end_source,
            .color = silver,
            .paint = Paint::greyed}};
}

void theme_levels(AssetLibrary& assets)
{
    for (std::size_t kind = 0; kind < level_badges.size(); ++kind) {
        for (int level = 1; level <= highest_level; ++level) {
            ImageParts badge = badge_of(level_badges.at(kind));
            badge.push_back({.image = level_digit(level / units::decimal_base), .place = level_tens});
            badge.push_back({.image = level_digit(level % units::decimal_base), .place = level_ones});
            assets.compose_image(dilemma::sub_screen::level_image(kind, level), std::move(badge));
        }
    }
}

}

void apply(AssetLibrary& assets)
{
    theme_background(assets);
    theme_levels(assets);
    assets.compose_image("blank_jacket", {{.image = "jacket/jk_004_dummy", .place = jacket_face}});
    theme_tabs(assets);
    theme_home_buttons(assets);
    theme_top_bar(assets);
}

}
