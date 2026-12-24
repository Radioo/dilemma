#include "core/song_folder.h"

#include <array>
#include <format>

namespace dilemma::song_folder {

namespace {

constexpr int jackets_per_song = 5;
constexpr std::array jacket_sizes{"_b", "_s", ""};
constexpr std::array difficulties{"1n", "2a", "3e", "4i", "5m"};
constexpr std::array preview_kinds{"s3v", "2dx"};

}

std::vector<std::string> menu_files(std::string_view library, std::string_view folder)
{
    const std::string_view music_id = folder.substr(0, folder.find('_'));
    std::vector<std::string> files;
    for (int jacket = 1; jacket <= jackets_per_song; ++jacket) {
        for (const char* size : jacket_sizes) {
            files.push_back(std::format("{}/{}/jk_{}_{}{}.png", library, folder, music_id, jacket, size));
        }
    }
    for (const char* kind : preview_kinds) {
        files.push_back(std::format("{0}/{1}/{1}_pre.{2}", library, folder, kind));
        for (const char* difficulty : difficulties) {
            files.push_back(std::format("{0}/{1}/{1}_pre_{2}.{3}", library, folder, difficulty, kind));
        }
    }
    return files;
}

}
