#include "sub_screen/panel_pieces.h"

#include "sub_screen/picture.h"

#include <array>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::array hidden_images{
    "rasis_i_feb", "grace_i_feb", "bg_smue", "glow_orange", "glow_ef_oran", "emblem_i_feb"};

constexpr float left_words_shift = 7.0F;
constexpr float logo_rise = 126.0F;
constexpr Box title_glow{0.0F, -143.5F, 1057.0F, 923.5F};

constexpr afp_math::Channels no_longer_clear{1.0F, 1.0F, 1.0F, 1.7F};

constexpr Box pad{0.0F, 0.0F, 342.0F, 570.0F};
constexpr Box close_button{0.0F, 0.0F, 58.0F, 58.0F};
constexpr Box close_button_to_pad{-4.0F, 0.0F, 0.0F, 58.0F};
constexpr Box plain_close_button{4.0F, 4.0F, 8.0F, 8.0F};
constexpr Box correct_key{1.5F, 0.0F, 199.5F, 94.0F};
constexpr Box correct_words{1.5F, 0.0F, 89.5F, 34.0F};
constexpr Box digit_two{0.0F, -2.0F, 66.0F, 64.0F};
constexpr Box digit_nine{0.0F, -1.0F, 66.0F, 65.0F};

constexpr Box storage_button{0.0F, 0.0F, 100.0F, 82.0F};
constexpr Box sound_mark{-14.0F, 7.0F, 4.0F, 25.0F};
constexpr Box search_glass{0.0F, -3.0F, 36.0F, 33.0F};
constexpr Box headphone_box{0.0F, 0.0F, 238.0F, 148.0F};
constexpr Box headphone_title{6.0F, 5.0F, 232.0F, 21.0F};
constexpr Box critical_words{0.0F, 1.5F, 120.0F, 23.5F};

void put(AssetLibrary& assets, const char* image, const Box& place)
{
    assets.compose_image(image, {{.image = image, .place = place}});
}

void dress_title(AssetLibrary& assets, Replacement logo)
{
    for (const char* image : hidden_images) {
        assets.compose_image(image, {});
    }
    logo.rise = logo_rise;
    assets.replace_image("logo_7_i_feb", logo);
    assets.compose_image("bg_title/bg_coa_lgreen_i_eab", {{.image = "bg_coa_lgreen_i_eab", .place = title_glow}});
}

void dress_number_pad(AssetLibrary& assets)
{
    assets.compose_image("tenkey_panel", {{.image = "tenkey_panel", .place = pad, .color = no_longer_clear}});
    assets.compose_image("key_tenkey_close",
        {{.image = "key_tenkey_close", .place = close_button, .color = no_longer_clear},
            {.image = "key_tenkey_close",
                .place = close_button_to_pad,
                .source = plain_close_button,
                .color = no_longer_clear}});
    put(assets, "key_tenkey_riturn", correct_key);
    put(assets, "key_tenkey_riturn_current", correct_key);
    put(assets, "tenkey_return", correct_words);
    put(assets, "tenkey_num_2", digit_two);
    put(assets, "tenkey_num_9", digit_nine);
}

void dress_keyboard(AssetLibrary& assets)
{
    constexpr Box backing{0.0F, 0.0F, 1920.0F, 490.0F};
    assets.compose_image("bg_under", {{.image = "bg_under", .place = backing, .color = no_longer_clear}});
    assets.compose_image("key_storage", {{.image = "key_storage", .place = storage_button, .color = no_longer_clear}});
    put(assets, "key_dakuten", sound_mark);
    put(assets, "key_handakuten", sound_mark);
    put(assets, "search_icon", search_glass);
}

}

Box centered_tab_words(std::string_view image, Box place)
{
    const bool left_of_middle = image == "icon_home" || image == "icon_search";
    const float shift = left_of_middle ? left_words_shift : 0.0F;
    return {place.left + shift, place.top, place.right + shift, place.bottom};
}

void dress_panel_pieces(AssetLibrary& assets, Replacement logo)
{
    dress_title(assets, std::move(logo));
    dress_number_pad(assets);
    dress_keyboard(assets);
    put(assets, "critical", critical_words);
    assets.compose_image("box_headphone",
        {{.image = "box_headphone", .place = headphone_box},
            {.image = "box_headphone", .place = headphone_title, .source = headphone_title, .paint = Paint::inked}});
}

}
