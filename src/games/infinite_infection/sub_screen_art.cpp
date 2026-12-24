#include "games/infinite_infection/sub_screen_art.h"

#include "games/infinite_infection/sub_screen_theme.h"

#include <array>
#include <format>

namespace dilemma::infinite_infection::sub_screen_art {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::ImageFiles;

constexpr float logo_scale = 0.95F;

struct ImageSource {
    const char* prefix = nullptr;
    const char* file = nullptr;
};

constexpr int jacket_files = 9;
constexpr std::array image_sources{
    ImageSource{.prefix = "infection_menu/", .file = "select_bg.ifs"},
    ImageSource{.prefix = "infection_title/", .file = "title_j.ifs"},
    ImageSource{.prefix = "infection_system/", .file = "cmn_sys_j.ifs"},
    ImageSource{.prefix = "infection_modes/", .file = "mode_select_j.ifs"},
    ImageSource{.prefix = "infection_select/", .file = "ms_sel_j.ifs"},
    ImageSource{.prefix = "infection_matching/", .file = "matching_j.ifs"},
    ImageSource{.prefix = "infection_station/", .file = "shop_j.ifs"},
};

constexpr std::array hidden_images{
    "rasis_i_feb", "grace_i_feb", "bg_smue", "glow_orange", "glow_ef_oran", "emblem_i_feb"};

}

ImageFiles image_files(const std::filesystem::path& graphics)
{
    ImageFiles files;
    for (const ImageSource& source : image_sources) {
        files.push_back({.prefix = source.prefix, .file = graphics / source.file});
    }
    for (int file = 0; file < jacket_files; ++file) {
        files.push_back({.prefix = "infection_jacket/", .file = graphics / std::format("s_jacket{:02}.ifs", file)});
    }
    return files;
}

void dress(AssetLibrary& assets)
{
    assets.replace_image("logo_7_i_feb", {.image = "infection_title/_logo", .scale = logo_scale});
    for (const char* image : hidden_images) {
        assets.compose_image(image, {});
    }
    sub_screen_theme::apply(assets);
}

}
