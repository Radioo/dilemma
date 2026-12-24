#include "games/booth/sub_screen_art.h"

#include "games/booth/sub_screen_theme.h"

#include <array>
#include <format>

namespace dilemma::booth::sub_screen_art {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Fit;
using dilemma::sub_screen::ImageFiles;
using dilemma::sub_screen::SheetTint;

constexpr float logo_scale = 1.7F;

struct ImageSource {
    const char* prefix = nullptr;
    const char* file = nullptr;
    SheetTint tint = SheetTint::none;
};

constexpr int jacket_files = 10;
constexpr std::array image_sources{
    ImageSource{.prefix = "booth_menu/", .file = "select_bg.bin"},
    ImageSource{.prefix = "booth_title/", .file = "title.bin"},
    ImageSource{.prefix = "booth_space/", .file = "bg_space.bin"},
    ImageSource{.prefix = "booth_system/", .file = "cmn_sys.bin"},
    ImageSource{.prefix = "booth_modes/", .file = "credit_select.bin"},
    ImageSource{.prefix = "booth_sort/", .file = "ms_sort.bin"},
    ImageSource{.prefix = "booth_select/", .file = "ms_sel_new.bin"},
    ImageSource{.prefix = "booth_matching/", .file = "maching.bin"},
    ImageSource{.prefix = "booth_song/", .file = "psd_title.bin"},
    ImageSource{.prefix = "booth_song/", .file = "psd_art.bin"},
    ImageSource{.prefix = "booth_song/", .file = "psd_effect.bin"},
    ImageSource{.prefix = "booth_song/", .file = "psd_illust.bin", .tint = SheetTint::white},
};

constexpr std::array hidden_images{
    "rasis_i_feb", "grace_i_feb", "bg_smue", "glow_orange", "glow_ef_oran", "emblem_i_feb"};

}

ImageFiles image_files(const std::filesystem::path& graphics)
{
    ImageFiles files;
    for (const ImageSource& source : image_sources) {
        files.push_back({.prefix = source.prefix, .file = graphics / source.file, .tint = source.tint});
    }
    for (int file = 0; file < jacket_files; ++file) {
        files.push_back({.prefix = "booth_jacket/", .file = graphics / std::format("psd_jacket{:02}.bin", file)});
    }
    return files;
}

void dress(AssetLibrary& assets)
{
    assets.replace_image("bg_smmain", {.image = "booth_space/bg_09", .fit = Fit::cover});
    assets.replace_image("bg_title/bg_smmain", {.image = "booth_menu/bg_10", .fit = Fit::cover, .turned = true});
    assets.replace_image("logo_7_i_feb", {.image = "booth_title/logo_test", .scale = logo_scale});
    for (const char* image : hidden_images) {
        assets.compose_image(image, {});
    }
    sub_screen_theme::apply(assets);
}

}
