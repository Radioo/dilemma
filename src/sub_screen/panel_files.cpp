#include "sub_screen/panel_files.h"

#include "hook/own_files.h"
#include "sub_screen/file_bytes.h"
#include "sub_screen/ifs_package.h"

#include <cstdint>
#include <span>
#include <vector>

namespace dilemma::sub_screen {

namespace {

constexpr const char* number_font_file = "font/0001";
constexpr const wchar_t* number_font_name = L"Continuum Medium";
constexpr const wchar_t* word_font_name = L"Dilemma Zen Maru Gothic";

std::vector<std::uint8_t> copy_of(std::span<const std::uint8_t> bytes)
{
    return {bytes.begin(), bytes.end()};
}

}

void add_panel_files(AssetLibrary& assets)
{
    assets.add_package(IfsPackage(copy_of(own_file(L"pictures"))));
}

GlyphPainters panel_fonts(const std::filesystem::path& game_graphics)
{
    return {GlyphPainter(read_file(game_graphics / number_font_file), {.name = number_font_name}), word_font()};
}

GlyphPainter word_font()
{
    return {copy_of(own_file(L"words")),
        {.name = word_font_name, .charset = SHIFTJIS_CHARSET, .sized_by = SizedBy::letter}};
}

LetterAtlas panel_letters()
{
    return read_letter_atlas(own_file(L"letters"));
}

}
