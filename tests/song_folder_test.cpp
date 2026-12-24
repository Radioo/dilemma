#include "core/song_folder.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace dilemma::song_folder {

namespace {

TEST_CASE("the menu files of a song are its jackets and previews", "[song_folder]")
{
    const std::vector<std::string> files = menu_files("/data/music", "0727_youknow_sdvx");
    CHECK(files.size() == 27);
    const auto* const path = GENERATE("jk_0727_1_b.png", "jk_0727_5_s.png", "jk_0727_3.png",
        "0727_youknow_sdvx_pre.s3v", "0727_youknow_sdvx_pre_4i.s3v", "0727_youknow_sdvx_pre_1n.2dx");
    CHECK(std::ranges::count(files, std::string("/data/music/0727_youknow_sdvx/") + path) == 1);
}

}

}
