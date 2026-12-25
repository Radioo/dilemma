#include "sub_screen/letter_atlas.h"

#include "sub_screen/byte_view.h"

#include <cstddef>

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t letter_field = 2;
constexpr std::size_t width_field = 4;
constexpr std::size_t height_field = 6;
constexpr std::size_t header_size = 8;

}

LetterAtlas read_letter_atlas(std::span<const std::uint8_t> file)
{
    const ByteView view(file);
    LetterAtlas letters;
    for (std::size_t at = 0; at < view.size();) {
        const std::size_t width = view.u16(at + width_field);
        const std::size_t height = view.u16(at + height_field);
        const std::span<const std::uint8_t> coverage = view.bytes(at + header_size, width * height);
        letters.emplace(SizedLetter{.size = view.u16(at), .letter = static_cast<wchar_t>(view.u16(at + letter_field))},
            LetterPicture{.width = static_cast<int>(width),
                .height = static_cast<int>(height),
                .coverage = {coverage.begin(), coverage.end()}});
        at += header_size + coverage.size();
    }
    return letters;
}

}
