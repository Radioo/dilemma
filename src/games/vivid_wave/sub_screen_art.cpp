#include "games/vivid_wave/sub_screen_art.h"

#include "games/vivid_wave/sub_screen_theme.h"
#include "sub_screen/panel_pieces.h"

#include <array>
#include <format>

namespace dilemma::vivid_wave::sub_screen_art {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::ImageFiles;

struct ImageSource {
    const char* prefix = nullptr;
    const char* file = nullptr;
};

constexpr std::array sources{
    ImageSource{.prefix = "vivid_title/", .file = "ver05/title.ifs"},
    ImageSource{.prefix = "vivid_system/", .file = "ver05/cmn_sys.ifs"},
    ImageSource{.prefix = "vivid_select/", .file = "ver05/ms_sel.ifs"},
    ImageSource{.prefix = "vivid_matching/", .file = "ver05/matching.ifs"},
    ImageSource{.prefix = "vivid_credit/", .file = "ver05/mode_credit.ifs"},
    ImageSource{.prefix = "vivid_event/", .file = "ver05/event_code.ifs"},
    ImageSource{.prefix = "vivid_tutorial/", .file = "ver05/tutorial.ifs"},
};
constexpr int jacket_files = 14;

}

ImageFiles image_files(const std::filesystem::path& graphics)
{
    ImageFiles files;
    for (const ImageSource& source : sources) {
        files.push_back({.prefix = source.prefix, .file = graphics / source.file});
    }
    for (int file = 0; file < jacket_files; ++file) {
        files.push_back({.prefix = "jacket/", .file = graphics / std::format("s_jacket{:02}.ifs", file)});
    }
    return files;
}

void dress(AssetLibrary& assets)
{
    dilemma::sub_screen::dress_panel_pieces(assets, {.image = "vivid_title/5_logo_01_i_eab"});
    sub_screen_theme::apply(assets);
}

}
