#include "sub_screen/music_database.h"

#include <windows.h>

#include <cstddef>

namespace dilemma::sub_screen {

namespace {

constexpr UINT shift_jis = 932;

}

pugi::xml_document load_music_database(const std::filesystem::path& file)
{
    pugi::xml_document document;
    document.load_file(file.c_str(), pugi::parse_default, pugi::encoding_utf8);
    return document;
}

std::wstring wide_from_shift_jis(std::string_view text)
{
    const auto length = static_cast<int>(text.size());
    std::wstring result(
        static_cast<std::size_t>(MultiByteToWideChar(shift_jis, 0, text.data(), length, nullptr, 0)), L'\0');
    MultiByteToWideChar(shift_jis, 0, text.data(), length, result.data(), static_cast<int>(result.size()));
    return result;
}

}
