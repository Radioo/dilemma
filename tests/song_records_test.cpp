#include "sub_screen/song_records.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>

using namespace dilemma::sub_screen;

namespace {

std::filesystem::path write_songs(const std::string& charts, int extra_version)
{
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "dilemma_song_records_test.xml";
    {
        std::ofstream out(file, std::ios::binary);
        out << std::format("<mdb><music id=\"7\"><info><title_name>Song</title_name><version>4</version>"
                           "<inf_ver>{}</inf_ver></info><difficulty>{}</difficulty></music></mdb>",
            extra_version, charts);
    }
    return file;
}

Songs songs_of(const std::string& charts, int extra_version)
{
    const std::filesystem::path file = write_songs(charts, extra_version);
    const AssetLibrary assets(SheetTint::none);
    Songs songs = read_song_records({.file = file, .no_jacket = "none"}, assets);
    std::filesystem::remove(file);
    return songs;
}

std::string level_image_of(const std::string& chart, int extra_version, std::size_t place)
{
    const Songs songs = songs_of(std::format("<{0}><difnum>18</difnum></{0}>", chart), extra_version);
    return songs.at(0).charts.at(place).value_or(Chart{}).level_image;
}

}

TEST_CASE("the fourth chart is named after the version that added it")
{
    CHECK(level_image_of("infinite", 2, 3) == level_image(3, 18));
    CHECK(level_image_of("infinite", 3, 3) == level_image(4, 18));
    CHECK(level_image_of("infinite", 4, 3) == level_image(5, 18));
    CHECK(level_image_of("infinite", 5, 3) == level_image(7, 18));
}

TEST_CASE("a maximum chart is the fifth one of its song")
{
    CHECK(level_image_of("maximum", 0, 4) == level_image(6, 18));
    CHECK(level_image_of("maximum", 3, 4) == level_image(6, 18));
}

TEST_CASE("a chart takes the jacket of the closest chart before it, under the name the game gives it")
{
    AssetLibrary assets(SheetTint::none);
    assets.add_images("jacket/",
        {.sheets = {{.width = 8, .height = 8}}, .images = {{"second song 1", {.area = {.right = 8, .bottom = 8}}}}});
    const std::filesystem::path file = write_songs("<infinite><difnum>18</difnum></infinite>", 5);
    const Songs songs = read_song_records(
        {.file = file,
            .jacket_prefix = "jacket/",
            .jacket_name
            = [](const SongKey& song,
                  std::size_t chart) { return std::format("{} {}", song.id == 7 ? "second song" : "", chart); },
            .no_jacket = "none"},
        assets);
    std::filesystem::remove(file);
    CHECK(songs.at(0).charts.at(3).value_or(Chart{}).jacket_image == "jacket/second song 1");
}

TEST_CASE("the large jacket is the one of the chart the small jacket belongs to")
{
    AssetLibrary assets(SheetTint::none);
    assets.add_images("jacket/",
        {.sheets = {{.width = 8, .height = 8}}, .images = {{"jk_004_0007_2", {.area = {.right = 8, .bottom = 8}}}}});
    const std::filesystem::path file = write_songs("<infinite><difnum>18</difnum></infinite>", 5);
    const SongRecords records{
        .file = file, .jacket_prefix = "jacket/", .no_jacket = "none", .large_jacket = large_jacket_with_version};
    const std::string jacket = read_song_records(records, assets).at(0).charts.at(3).value_or(Chart{}).large_jacket;
    const std::string without
        = read_song_records(records, AssetLibrary(SheetTint::none)).at(0).charts.at(3).value_or(Chart{}).large_jacket;
    std::filesystem::remove(file);
    CHECK(jacket.ends_with("graphics/jk/jk_004_0007_2_b.ifs"));
    CHECK(without.empty());
}

TEST_CASE("a chart without a level is left out")
{
    const Songs songs = songs_of("<novice><difnum>5</difnum></novice><maximum><difnum>0</difnum></maximum>", 0);
    REQUIRE(songs.size() == 1);
    CHECK(songs.front().charts.at(0).has_value());
    CHECK_FALSE(songs.front().charts.at(4).has_value());
}

TEST_CASE("the old letter for a long o is written as the one the panel's pictures know")
{
    const Songs songs = songs_of("<novice><difnum>5</difnum><effected_by>Gr"
                                 "\xE9\x8B"
                                 "n</effected_by></novice>",
        5);
    CHECK(songs.at(0).charts.at(0).value_or(Chart{}).effector == L"Gr\u745Fn");
}
