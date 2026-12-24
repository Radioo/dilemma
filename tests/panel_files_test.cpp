#include "sub_screen/panel_files.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>

using dilemma::sub_screen::find_panel_graphics;

namespace {

using namespace std::string_view_literals;

constexpr std::string_view december_2025 = "\x6C\xAD\x8F\x89\x00\x03\xFF\xFC\x69\x3F\x94\x2A"sv;
constexpr std::string_view november_2026 = "\x6C\xAD\x8F\x89\x00\x03\xFF\xFC\x6A\x15\x2C\xAF"sv;

std::filesystem::path games_folder()
{
    std::filesystem::path games = std::filesystem::temp_directory_path() / "dilemma_panel_files";
    std::filesystem::remove_all(games);
    std::filesystem::create_directories(games / "booth");
    return games;
}

std::filesystem::path add_game(const std::filesystem::path& game, std::string_view package)
{
    std::filesystem::path graphics = game / "data" / "graphics";
    for (const char* folder : {"ver06", "ver07", "font"}) {
        std::filesystem::create_directories(graphics / folder);
    }
    for (const char* file : {"ver07/submonitor.ifs", "ver07/submonitor_ja.ifs", "ver07/psd_num.ifs",
             "ver06/touch_effect.ifs", "font/0001", "font/DF-HeiSeiMaruGothic-W4.ttc"}) {
        std::ofstream(graphics / file, std::ios::binary) << package;
    }
    return graphics;
}

}

TEST_CASE("the sub screen's pictures are found in the folder of a game next to this one")
{
    const std::filesystem::path games = games_folder();
    const std::filesystem::path graphics = add_game(games / "nabla", "x");
    CHECK(find_panel_graphics(games / "booth") == graphics);

    std::filesystem::remove(graphics / "font/DF-HeiSeiMaruGothic-W4.ttc");
    CHECK(find_panel_graphics(games / "booth") == std::nullopt);
    std::filesystem::remove_all(games);
}

TEST_CASE("the unfinished pictures in an EXCEED GEAR folder lose to the newer ones of NABLA")
{
    const std::filesystem::path games = games_folder();
    add_game(games / "6", december_2025);
    const std::filesystem::path nabla = add_game(games / "7", november_2026);
    add_game(games / "8", december_2025);

    CHECK(find_panel_graphics(games / "booth") == nabla);
    std::filesystem::remove_all(games);
}
