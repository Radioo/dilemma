#include "games/booth/song_catalog.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

using dilemma::booth::song_catalog::read;
using namespace dilemma::sub_screen;

TEST_CASE("a BOOTH song is shown with its written title, one without a written title with its plain one")
{
    const std::filesystem::path database = std::filesystem::temp_directory_path() / "dilemma_booth_songs.xml";
    std::ofstream(database) << R"(<mdb><music id="4"><info attr="ascii">sakuhana</info></music>)"
                               R"(<music id="20"><info attr="ascii">two_words</info></music></mdb>)";
    const Songs songs = read(database, AssetLibrary(SheetTint::none));
    std::filesystem::remove(database);

    REQUIRE(songs.size() == 2);
    CHECK(songs.front().title == L"凛として咲く花の如く スプーキィテルミィンミックス");
    CHECK(songs.front().artist == L"マチゲリータ");
    CHECK(songs.back().title == L"two words");
    CHECK(songs.back().artist.empty());
}
