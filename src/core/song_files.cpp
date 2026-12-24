#include "core/song_files.h"

#include <array>
#include <format>

namespace dilemma::song_files {

namespace {

constexpr std::string_view song_id = "001_0001";
constexpr std::array difficulties{"1n", "2a", "3e", "4i", "5m"};
constexpr std::array jacket_sizes{'s', 'b'};

std::string_view song_of(std::string_view preview)
{
    return preview.substr(preview.rfind('/') + 1).substr(0, song_id.size());
}

}

std::string jackets_for_preview(std::string_view preview)
{
    return std::format("{}/jk_{}_", jacket_folder, song_of(preview));
}

std::vector<std::string> looked_up_for_preview(std::string_view preview)
{
    std::vector<std::string> files;
    const std::string jackets = jackets_for_preview(preview);
    for (const std::string_view difficulty : difficulties) {
        files.push_back(std::format("{}/{}_pre_{}.2dx", preview_folder, song_of(preview), difficulty));
        for (const char size : jacket_sizes) {
            files.push_back(std::format("{}{}_{}.ifs", jackets, difficulty.front(), size));
        }
    }
    return files;
}

}
