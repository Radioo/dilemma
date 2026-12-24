#include "sub_screen/letter_atlas.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"
#include "sub_screen/music_database.h"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

namespace dilemma::sub_screen {

namespace {

using Bytes = std::span<const std::uint8_t>;

struct Record {
    std::uint32_t group = 0;
    std::uint32_t size = 0;
    std::uint32_t letter = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t unused = 0;
    std::uint64_t picture = 0;
};

constexpr std::string_view records_section = ".data";
constexpr std::uint32_t last_group = 32;
constexpr std::uint32_t largest_side = 256;
constexpr std::uint32_t first_wide_letter = 0x100;
constexpr std::uint32_t last_letter = 0xFFFF;
constexpr int margins_per_size = 20;
constexpr std::uint8_t clear = 0;
constexpr std::uint8_t solid = 0xFF;

template <typename Value> Value value_at(Bytes bytes, std::size_t at)
{
    Value value{};
    std::memcpy(&value, ByteView(bytes).bytes(at, sizeof(Value)).data(), sizeof(Value));
    return value;
}

class Library {
public:
    explicit Library(Bytes bytes) : m_bytes(bytes)
    {
        const auto header_at = static_cast<std::size_t>(value_at<IMAGE_DOS_HEADER>(bytes, 0).e_lfanew);
        const auto header = value_at<IMAGE_NT_HEADERS64>(bytes, header_at);
        m_base = header.OptionalHeader.ImageBase;
        const std::size_t first
            = header_at + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) + header.FileHeader.SizeOfOptionalHeader;
        for (std::size_t section = 0; section < header.FileHeader.NumberOfSections; ++section) {
            m_sections.push_back(value_at<IMAGE_SECTION_HEADER>(bytes, first + section * sizeof(IMAGE_SECTION_HEADER)));
        }
    }

    [[nodiscard]] Bytes section(std::string_view name) const
    {
        const auto found = std::ranges::find_if(m_sections, [&](const IMAGE_SECTION_HEADER& each) {
            return std::ranges::equal(name, std::span(each.Name).first(name.size()));
        });
        return found == m_sections.end() ? Bytes{} : contents(*found);
    }

    [[nodiscard]] Bytes from(std::uint64_t address) const
    {
        for (const IMAGE_SECTION_HEADER& each : m_sections) {
            const std::uint64_t start = m_base + each.VirtualAddress;
            if (address >= start && address - start < each.SizeOfRawData) {
                return contents(each).subspan(static_cast<std::size_t>(address - start));
            }
        }
        return {};
    }

private:
    [[nodiscard]] Bytes contents(const IMAGE_SECTION_HEADER& section) const
    {
        return ByteView(m_bytes).bytes(section.PointerToRawData, section.SizeOfRawData);
    }

    Bytes m_bytes;
    std::uint64_t m_base = 0;
    std::vector<IMAGE_SECTION_HEADER> m_sections;
};

bool is_side(std::uint32_t length)
{
    return length > 0 && length <= largest_side;
}

std::optional<Record> record_at(const Library& library, Bytes data, std::size_t at)
{
    if (at + sizeof(Record) > data.size()) {
        return std::nullopt;
    }
    const auto record = value_at<Record>(data, at);
    const bool shaped = record.group > 0 && record.group <= last_group && is_side(record.size) && is_side(record.width)
        && is_side(record.height) && record.unused == 0;
    const bool lettered = record.letter >= first_wide_letter && record.letter <= last_letter;
    if (!shaped || !lettered || library.from(record.picture).empty()) {
        return std::nullopt;
    }
    return record;
}

std::vector<Record> longest_run(const Library& library)
{
    const Bytes data = library.section(records_section);
    std::vector<Record> longest;
    for (std::size_t at = 0; at + sizeof(Record) <= data.size(); at += alignof(Record)) {
        std::vector<Record> run;
        while (const std::optional<Record> record = record_at(library, data, at)) {
            run.push_back(*record);
            at += sizeof(Record);
        }
        if (run.size() > longest.size()) {
            longest = std::move(run);
        }
    }
    return longest;
}

std::vector<std::uint8_t> unpacked(Bytes packed, std::size_t count)
{
    std::vector<std::uint8_t> coverage;
    for (std::size_t at = 0; coverage.size() < count; ++at) {
        const auto amount = value_at<std::uint8_t>(packed, at);
        if (amount == clear || amount == solid) {
            ++at;
            coverage.insert(coverage.end(), value_at<std::uint8_t>(packed, at), amount);
        } else {
            coverage.push_back(amount);
        }
    }
    coverage.resize(count);
    return coverage;
}

wchar_t letter_of(const Record& record)
{
    const std::string written{
        static_cast<char>(record.letter >> units::bits_per_byte), static_cast<char>(record.letter)};
    const std::wstring wide = wide_from_shift_jis(written);
    return wide.empty() ? L'\0' : wide.front();
}

bool has_ink(const LetterPicture& letter, int column)
{
    return std::ranges::any_of(std::views::iota(0, letter.height),
        [&](int row) { return letter.coverage[static_cast<std::size_t>(row * letter.width + column)] != clear; });
}

}

LetterPicture with_even_margins(const LetterPicture& letter, int margin)
{
    const auto columns = std::views::iota(0, letter.width);
    const auto inked = [&](int column) { return has_ink(letter, column); };
    const auto first = std::ranges::find_if(columns, inked);
    if (first == columns.end()) {
        return letter;
    }
    const int left = *first - margin;
    const int right = *std::ranges::find_if(columns | std::views::reverse, inked) + 1 + margin;
    LetterPicture even{.width = right - left, .height = letter.height};
    for (int row = 0; row < letter.height; ++row) {
        for (int column = left; column < right; ++column) {
            const bool inside = column >= 0 && column < letter.width;
            even.coverage.push_back(
                inside ? letter.coverage[static_cast<std::size_t>(row * letter.width + column)] : clear);
        }
    }
    return even;
}

LetterAtlas read_letter_atlas(std::span<const std::uint8_t> library)
{
    const Library image(library);
    LetterAtlas pictures;
    for (const Record& record : longest_run(image)) {
        const std::size_t pixels = static_cast<std::size_t>(record.width) * record.height;
        const SizedLetter letter{.size = static_cast<int>(record.size), .letter = letter_of(record)};
        const LetterPicture picture{.width = static_cast<int>(record.width),
            .height = static_cast<int>(record.height),
            .coverage = unpacked(image.from(record.picture), pixels)};
        pictures.insert_or_assign(letter, with_even_margins(picture, letter.size / margins_per_size));
    }
    return pictures;
}

}
