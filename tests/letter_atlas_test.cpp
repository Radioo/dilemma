#include "sub_screen/letter_atlas.h"

#include "sub_screen/byte_view.h"

#include <catch2/catch_test_macros.hpp>

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

using namespace dilemma::sub_screen;

namespace {

constexpr std::uint64_t image_base = 0x180000000;
constexpr std::uint32_t data_rva = 0x3000;
constexpr std::uint32_t data_file_offset = 0x400;
constexpr std::uint32_t data_size = 0x200;
constexpr std::size_t records_at = 0x40;
constexpr std::size_t pictures_at = 0x100;

struct Entry {
    std::uint32_t group = 0;
    std::uint32_t size = 0;
    std::uint32_t letter = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t unused = 0;
    std::uint64_t picture = 0;
};

template <typename Value> void put(std::vector<std::uint8_t>& bytes, std::size_t at, const Value& value)
{
    std::memcpy(std::span(bytes).subspan(at, sizeof(Value)).data(), &value, sizeof(Value));
}

std::vector<std::uint8_t> library_with(const std::vector<Entry>& entries, const std::vector<std::uint8_t>& packed)
{
    std::vector<std::uint8_t> bytes(data_file_offset + data_size);
    put(bytes, 0, IMAGE_DOS_HEADER{.e_lfanew = sizeof(IMAGE_DOS_HEADER)});
    IMAGE_NT_HEADERS64 header{};
    header.FileHeader.NumberOfSections = 1;
    header.FileHeader.SizeOfOptionalHeader = sizeof(IMAGE_OPTIONAL_HEADER64);
    header.OptionalHeader.ImageBase = image_base;
    put(bytes, sizeof(IMAGE_DOS_HEADER), header);
    IMAGE_SECTION_HEADER section{
        .VirtualAddress = data_rva, .SizeOfRawData = data_size, .PointerToRawData = data_file_offset};
    std::ranges::copy(std::string_view(".data"), std::begin(section.Name));
    put(bytes, sizeof(IMAGE_DOS_HEADER) + sizeof(IMAGE_NT_HEADERS64), section);
    for (std::size_t index = 0; index < entries.size(); ++index) {
        put(bytes, data_file_offset + records_at + index * sizeof(Entry), entries.at(index));
    }
    std::ranges::copy(packed, bytes.begin() + data_file_offset + pictures_at);
    return bytes;
}

constexpr std::uint64_t first_picture = image_base + data_rva + pictures_at;

}

TEST_CASE("the letter atlas is found in the library and its pictures are unpacked")
{
    const LetterAtlas atlas = read_letter_atlas(library_with(
        {{.group = 7, .size = 36, .letter = 0xEA99, .width = 3, .height = 2, .picture = first_picture},
            {.group = 5, .size = 22, .letter = 0xEA9B, .width = 1, .height = 1, .picture = first_picture + 5}},
        {0, 2, 100, 0xFF, 3, 7}));
    REQUIRE(atlas.size() == 2);
    const LetterPicture& accented = atlas.at({.size = 36, .letter = L'\u9F77'});
    CHECK(accented.width == 5);
    CHECK(accented.height == 2);
    CHECK(accented.coverage == std::vector<std::uint8_t>{0, 0, 0, 100, 0, 0, 0xFF, 0xFF, 0xFF, 0});
    CHECK(atlas.at({.size = 22, .letter = L'\u9F76'}).coverage == std::vector<std::uint8_t>{0, 7, 0});
}

TEST_CASE("a letter gets the same narrow margin on both sides, whatever its picture had")
{
    const LetterPicture wide{.width = 6, .height = 2, .coverage = {0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 8, 0}};
    const LetterPicture even = with_even_margins(wide, 1);
    CHECK(even.width == 4);
    CHECK(even.height == 2);
    CHECK(even.coverage == std::vector<std::uint8_t>{0, 9, 0, 0, 0, 0, 8, 0});
}

TEST_CASE("a letter without ink keeps its width, because it is a space")
{
    const LetterPicture space{.width = 3, .height = 1, .coverage = {0, 0, 0}};
    CHECK(with_even_margins(space, 1).width == 3);
}

TEST_CASE("an entry whose picture lies outside the library is no letter")
{
    CHECK(read_letter_atlas(
        library_with({{.group = 7, .size = 36, .letter = 0xEA99, .width = 3, .height = 2, .picture = image_base}}, {}))
            .empty());
}

TEST_CASE("a file that is no library is refused")
{
    CHECK_THROWS_AS(read_letter_atlas(std::vector<std::uint8_t>(10)), BadData);
}
