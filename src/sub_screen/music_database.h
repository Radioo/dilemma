#pragma once

#include <pugixml.hpp>

#include <filesystem>
#include <string>
#include <string_view>

namespace dilemma::sub_screen {

[[nodiscard]] pugi::xml_document load_music_database(const std::filesystem::path& file);
[[nodiscard]] std::wstring wide_from_shift_jis(std::string_view text);

}
