#include "core/song_files.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace dilemma::song_files {

namespace {

TEST_CASE("a preview names the jackets of its song", "[song_files]")
{
    const auto* const preview
        = GENERATE("/data/sound/preview/003_0451_pre.2dx", "/data/sound/preview/003_0451_pre_3e.2dx");
    CHECK(jackets_for_preview(preview) == "/data/graphics/jk/jk_003_0451_");
}

TEST_CASE("the files looked up for a song are its previews and jackets of every difficulty", "[song_files]")
{
    const std::vector<std::string> files = looked_up_for_preview("/data/sound/preview/004_1138_pre.2dx");
    CHECK(files.size() == 15);
    const auto* const path
        = GENERATE("/data/sound/preview/004_1138_pre_1n.2dx", "/data/sound/preview/004_1138_pre_5m.2dx",
            "/data/graphics/jk/jk_004_1138_1_s.ifs", "/data/graphics/jk/jk_004_1138_5_b.ifs");
    CHECK(std::ranges::count(files, std::string(path)) == 1);
}

}

}
