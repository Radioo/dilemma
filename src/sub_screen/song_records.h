#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/song.h"

#include <cstddef>
#include <filesystem>
#include <string>

namespace dilemma::sub_screen {

struct SongKey {
    unsigned version = 0;
    unsigned id = 0;
    std::string name;
};

using JacketFile = std::string (*)(const SongKey& song, std::size_t chart);
using JacketName = std::string (*)(const SongKey& song, std::size_t chart);

[[nodiscard]] std::string jacket_with_version(const SongKey& song, std::size_t chart);
[[nodiscard]] std::string large_jacket_with_version(const SongKey& song, std::size_t chart);

struct SongRecords {
    std::filesystem::path file;
    std::string jacket_prefix;
    JacketName jacket_name = jacket_with_version;
    std::string no_jacket;
    JacketFile large_jacket = nullptr;
};

[[nodiscard]] Songs read_song_records(const SongRecords& records, const AssetLibrary& assets);

}
