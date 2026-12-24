#include "sub_screen/texture_package.h"

#include "sub_screen/byte_view.h"
#include "sub_screen/lz77.h"

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::sub_screen {

namespace {

constexpr std::uint32_t magic = 0x54585032;
constexpr std::size_t flags_field = 20;
constexpr std::size_t first_section = 24;
constexpr std::size_t word_size = 4;
constexpr std::uint32_t packed_textures = 0x40000;
constexpr int half_pixels = 2;

struct Table {
    std::size_t count = 0;
    std::size_t at = 0;
};

struct Tables {
    Table textures;
    Table cells;
    Table cell_names;
};

struct Section {
    std::uint32_t flag = 0;
    bool counted = false;
    Table Tables::* table = nullptr;
};

constexpr std::array<Section, 4> sections{{
    {.flag = 0x1, .counted = true, .table = &Tables::textures},
    {.flag = 0x2},
    {.flag = 0x8, .counted = true, .table = &Tables::cells},
    {.flag = 0x10, .table = &Tables::cell_names},
}};

Tables read_tables(const ByteView& file)
{
    const std::uint32_t flags = file.u32(flags_field);
    Tables tables;
    std::size_t at = first_section;
    for (const Section& section : sections) {
        if ((flags & section.flag) == 0) {
            continue;
        }
        Table table;
        if (section.counted) {
            table.count = file.u32(at);
            at += word_size;
        }
        table.at = file.u32(at);
        at += word_size;
        if (section.table != nullptr) {
            tables.*section.table = table;
        }
    }
    return tables;
}

std::string shown_name(std::string name)
{
    constexpr std::uint8_t first_plain = 0x20;
    constexpr std::uint8_t first_hidden = 0xA0;
    constexpr unsigned hidden_by = 0x80;
    if (name.empty()) {
        return name;
    }
    const auto first = static_cast<std::uint8_t>(name.front());
    if (first >= first_plain && first < first_hidden) {
        return name;
    }
    for (char& letter : name) {
        letter = static_cast<char>(static_cast<std::uint8_t>(letter) + hidden_by);
    }
    return name;
}

TextureSheet read_sheet(const std::vector<std::uint8_t>& texture)
{
    constexpr std::size_t width_field = 16;
    constexpr std::size_t height_field = 18;
    constexpr std::size_t format_field = 20;
    constexpr std::size_t header_size = 64;
    constexpr std::uint8_t opaque_format = 15;
    constexpr std::size_t bgra_bytes = 4;
    constexpr std::uint8_t opaque = 0xFF;
    const ByteView view(texture);
    TextureSheet sheet{.width = view.u16(width_field), .height = view.u16(height_field)};
    const bool has_alpha = view.u8(format_field) != opaque_format;
    const std::size_t texels = static_cast<std::size_t>(sheet.width) * static_cast<std::size_t>(sheet.height);
    const std::size_t texel_bytes = has_alpha ? bgra_bytes : bgra_bytes - 1;
    const std::span<const std::uint8_t> pixels = view.bytes(header_size, texels * texel_bytes);
    sheet.pixels.reserve(texels * bgra_bytes);
    for (std::size_t texel = 0; texel < texels; ++texel) {
        const std::span<const std::uint8_t> channels = pixels.subspan(texel * texel_bytes, texel_bytes);
        sheet.pixels.insert(sheet.pixels.end(), channels.begin(), channels.end());
        if (!has_alpha) {
            sheet.pixels.push_back(opaque);
        }
    }
    return sheet;
}

void read_sheets(const ByteView& file, const Table& table, TextureSheets& result)
{
    constexpr std::size_t entry_size = 12;
    constexpr std::size_t offset_field = 8;
    const bool packed = (file.u32(flags_field) & packed_textures) != 0;
    for (std::size_t index = 0; index < table.count; ++index) {
        const std::size_t entry = table.at + index * entry_size;
        const std::span<const std::uint8_t> stored
            = file.bytes(file.u32(entry + offset_field), file.u32(entry + word_size));
        result.sheets.push_back(
            read_sheet(packed ? unpack_block(stored) : std::vector<std::uint8_t>(stored.begin(), stored.end())));
    }
}

SheetImage read_cell(const ByteView& file, const Table& cells, std::size_t index)
{
    constexpr std::size_t cell_size = 10;
    if (index >= cells.count) {
        throw BadData("a name without its picture");
    }
    const ByteView cell = file.part(cells.at + index * cell_size, cell_size);
    constexpr std::size_t left = 2;
    constexpr std::size_t top = 4;
    constexpr std::size_t right = 6;
    constexpr std::size_t bottom = 8;
    return {.sheet = cell.u16(0),
        .area = {.left = cell.u16(left) / half_pixels,
            .top = cell.u16(top) / half_pixels,
            .right = cell.u16(right) / half_pixels,
            .bottom = cell.u16(bottom) / half_pixels}};
}

}

TextureSheets read_texture_package(std::span<const std::uint8_t> bytes)
{
    const ByteView file(bytes);
    if (file.u32(0) != magic) {
        throw BadData("not a texture package");
    }
    const Tables tables = read_tables(file);
    TextureSheets result;
    read_sheets(file, tables.textures, result);
    if (tables.cell_names.at == 0) {
        return result;
    }
    constexpr std::size_t name_count = 16;
    constexpr std::size_t name_table = 24;
    constexpr std::size_t name_size = 12;
    constexpr std::size_t name_field = 8;
    const std::size_t names = file.u32(tables.cell_names.at + name_table);
    for (std::size_t index = 0; index < file.u32(tables.cell_names.at + name_count); ++index) {
        const std::size_t entry = names + index * name_size;
        result.images.insert_or_assign(shown_name(file.text(file.u32(entry + name_field))),
            read_cell(file, tables.cells, file.u32(entry + word_size)));
    }
    return result;
}

}
