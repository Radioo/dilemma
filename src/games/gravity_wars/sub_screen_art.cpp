#include "games/gravity_wars/sub_screen_art.h"

#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/heavenly_sub_screen_theme.h"
#include "games/gravity_wars/sub_screen_theme.h"
#include "sub_screen/panel_pieces.h"

#include <array>
#include <format>
#include <span>

namespace dilemma::gravity_wars::sub_screen_art {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::ImageFiles;

struct ImageSource {
    const char* prefix = nullptr;
    const char* file = nullptr;
};

constexpr std::array gravity_wars_sources{
    ImageSource{.prefix = "gravity_title/", .file = "ver03/title.ifs"},
    ImageSource{.prefix = "gravity_system/", .file = "ver03/cmn_sys.ifs"},
    ImageSource{.prefix = "gravity_modes/", .file = "ver03/mode_select.ifs"},
    ImageSource{.prefix = "gravity_select/", .file = "ver03/ms_sel.ifs"},
    ImageSource{.prefix = "gravity_station/", .file = "ver03/shop.ifs"},
};

constexpr std::array heavenly_haven_sources{
    ImageSource{.prefix = "heavenly_title/", .file = "ver04/title.ifs"},
    ImageSource{.prefix = "heavenly_matching/", .file = "ver04/matching.ifs"},
    ImageSource{.prefix = "heavenly_system/", .file = "ver04/cmn_sys.ifs"},
    ImageSource{.prefix = "heavenly_skill/", .file = "ver04/skill_sel.ifs"},
    ImageSource{.prefix = "heavenly_result/", .file = "ver04/total_result.ifs"},
    ImageSource{.prefix = "heavenly_card/", .file = "ver04/card_data_result.ifs"},
    ImageSource{.prefix = "heavenly_grade/", .file = "ver04/result.ifs"},
    ImageSource{.prefix = "heavenly_tutorial/", .file = "ver04/tutorial.ifs"},
};

struct Art {
    std::span<const ImageSource> sources;
    int jacket_files = 0;
    const char* logo = nullptr;
    float logo_scale = 1.0F;
    void (*apply_theme)(AssetLibrary& assets) = nullptr;
};

constexpr PerEdition<Art> art{
    .gravity_wars{.sources = gravity_wars_sources,
        .jacket_files = 16,
        .logo = "gravity_title/3_logo_all_i_eab",
        .logo_scale = 0.94F,
        .apply_theme = sub_screen_theme::apply},
    .heavenly_haven{.sources = heavenly_haven_sources,
        .jacket_files = 26,
        .logo = "heavenly_title/4_logo_01_i_eab",
        .apply_theme = heavenly_sub_screen_theme::apply},
};

}

ImageFiles image_files(const std::filesystem::path& graphics)
{
    ImageFiles files;
    for (const ImageSource& source : art->sources) {
        files.push_back({.prefix = source.prefix, .file = graphics / source.file});
    }
    for (int file = 0; file < art->jacket_files; ++file) {
        files.push_back({.prefix = "jacket/", .file = graphics / std::format("s_jacket{:02}.ifs", file)});
    }
    return files;
}

void dress(AssetLibrary& assets)
{
    dilemma::sub_screen::dress_panel_pieces(assets, {.image = art->logo, .scale = art->logo_scale});
    art->apply_theme(assets);
}

}
