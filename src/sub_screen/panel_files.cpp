#include "sub_screen/panel_files.h"

#include "sub_screen/file_bytes.h"
#include "sub_screen/ifs_package.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <system_error>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::array packages{
    "ver07/submonitor.ifs", "ver07/submonitor_ja.ifs", "ver07/psd_num.ifs", "ver06/touch_effect.ifs"};
constexpr const char* number_font_file = "font/0001";
constexpr const wchar_t* number_font_name = L"Continuum Medium";
constexpr const char* word_font_file = "font/DF-HeiSeiMaruGothic-W4.ttc";
constexpr const char* letters_file = "modules/soundvoltex.dll";
constexpr const wchar_t* word_font_name = L"DFPHSMaruGothic-W4";

bool has_panel_files(const std::filesystem::path& graphics)
{
    const auto is_there = [&](const char* file) {
        std::error_code failure;
        return std::filesystem::exists(graphics / file, failure);
    };
    return std::ranges::all_of(packages, is_there) && is_there(number_font_file) && is_there(word_font_file);
}

}

std::optional<std::filesystem::path> find_panel_graphics(const std::filesystem::path& game_folder)
{
    std::error_code failure;
    std::optional<std::filesystem::path> newest;
    std::uint32_t newest_time = 0;
    for (const auto& folder : std::filesystem::directory_iterator(game_folder.parent_path(), failure)) {
        std::filesystem::path graphics = folder.path() / "data" / "graphics";
        if (!has_panel_files(graphics)) {
            continue;
        }
        const std::uint32_t time = ifs_build_time(graphics / packages.front());
        if (!newest || time > newest_time) {
            newest = std::move(graphics);
            newest_time = time;
        }
    }
    return newest;
}

void add_panel_files(AssetLibrary& assets, const std::filesystem::path& graphics)
{
    for (const char* package : packages) {
        assets.add_package(IfsPackage::load(graphics / package));
    }
}

GlyphPainters panel_fonts(const std::filesystem::path& graphics)
{
    return {GlyphPainter(graphics / number_font_file, {.name = number_font_name}),
        GlyphPainter(graphics / word_font_file, {.name = word_font_name, .charset = SHIFTJIS_CHARSET})};
}

LetterAtlas panel_letters(const std::filesystem::path& graphics)
{
    return read_letter_atlas(read_file(graphics.parent_path().parent_path() / letters_file));
}

}
