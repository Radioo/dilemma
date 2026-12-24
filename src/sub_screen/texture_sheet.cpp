#include "sub_screen/texture_sheet.h"

#include "sub_screen/byte_view.h"
#include "sub_screen/kbin.h"
#include "sub_screen/lz77.h"

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::string_view directory = "tex";
constexpr int half_pixels = 2;
constexpr std::size_t rect_right = 2;
constexpr std::size_t rect_top = 4;
constexpr std::size_t rect_bottom = 6;

struct PixelCell {
    int side = 0;
    std::size_t bytes = 0;
};
constexpr PixelCell bgra_cell{.side = 1, .bytes = 4};
constexpr PixelCell bc1_cell{.side = 4, .bytes = 8};
constexpr PixelCell bc3_cell{.side = 4, .bytes = 16};

const PixelCell& cell_of(PixelFormat format)
{
    switch (format) {
    case PixelFormat::bc1:
        return bc1_cell;
    case PixelFormat::bc3:
        return bc3_cell;
    default:
        return bgra_cell;
    }
}

const kbin::Node& required_child(const kbin::Node& node, std::string_view name)
{
    const kbin::Node* child = node.child(name);
    if (child == nullptr) {
        throw BadData(std::format("texture list entry without {}", name));
    }
    return *child;
}

PixelRect read_area(const kbin::Node& image, std::string_view name)
{
    const ByteView rect(required_child(image, name).value);
    return {.left = rect.u16(0) / half_pixels,
        .top = rect.u16(rect_top) / half_pixels,
        .right = rect.u16(rect_right) / half_pixels,
        .bottom = rect.u16(rect_bottom) / half_pixels};
}

void swap_words(std::vector<std::uint8_t>& pixels)
{
    for (std::size_t at = 0; at + 1 < pixels.size(); at += 2) {
        std::swap(pixels[at], pixels[at + 1]);
    }
}

void place(TextureSheet& sheet, const PixelRect& area, std::span<const std::uint8_t> pixels)
{
    const PixelCell& cell = cell_of(sheet.format);
    const RowLayout sheet_rows = rows_of(sheet.format, sheet.width, sheet.height);
    const RowLayout image_rows = rows_of(sheet.format, area.width(), area.height());
    const auto top = static_cast<std::size_t>(area.top / cell.side);
    const auto left = static_cast<std::size_t>(area.left / cell.side);
    for (std::size_t row = 0; row < image_rows.rows; ++row) {
        const std::size_t from = row * image_rows.bytes;
        const std::size_t to = (top + row) * sheet_rows.bytes + left * cell.bytes;
        if (from + image_rows.bytes > pixels.size() || to + image_rows.bytes > sheet.pixels.size()) {
            throw BadData("an image does not fit its texture");
        }
        std::ranges::copy(
            pixels.subspan(from, image_rows.bytes), sheet.pixels.begin() + static_cast<std::ptrdiff_t>(to));
    }
}

TextureSheet empty_sheet(const kbin::Node& texture)
{
    const ByteView size(required_child(texture, "size").value);
    TextureSheet sheet{.width = size.u16(0), .height = size.u16(sizeof(std::uint16_t))};
    sheet.format = pixel_format_named(texture.attribute("format"));
    const RowLayout rows = rows_of(sheet.format, sheet.width, sheet.height);
    sheet.pixels.resize(rows.rows * rows.bytes);
    return sheet;
}

class SheetReader {
public:
    SheetReader(const IfsPackage& package, bool compressed) : m_package(&package), m_compressed(compressed) {}

    void read(const kbin::Node& texture)
    {
        m_sheet = empty_sheet(texture);
        for (const kbin::Node& image : texture.children) {
            if (image.name == "image") {
                read_image(image);
            }
        }
        m_result.sheets.push_back(std::move(m_sheet));
    }

    [[nodiscard]] TextureSheets take() { return std::move(m_result); }

private:
    void read_image(const kbin::Node& image)
    {
        const std::string name = image.attribute("name");
        const std::optional<std::span<const std::uint8_t>> file = m_package->find(directory, name);
        if (!file) {
            return;
        }
        std::vector<std::uint8_t> pixels
            = m_compressed ? unpack_block(*file) : std::vector<std::uint8_t>(file->begin(), file->end());
        if (m_sheet.format != PixelFormat::bgra) {
            swap_words(pixels);
        }
        place(m_sheet, read_area(image, "imgrect"), pixels);
        m_result.images.emplace(name, SheetImage{.sheet = m_result.sheets.size(), .area = read_area(image, "uvrect")});
    }

    const IfsPackage* m_package;
    bool m_compressed;
    TextureSheet m_sheet;
    TextureSheets m_result;
};

}

PixelFormat pixel_format_named(std::string_view name)
{
    if (name == "dxt1") {
        return PixelFormat::bc1;
    }
    if (name == "dxt5") {
        return PixelFormat::bc3;
    }
    if (name == "argb8888rev") {
        return PixelFormat::bgra;
    }
    throw BadData(std::format("unknown texture format {}", name));
}

RowLayout rows_of(PixelFormat format, int width, int height)
{
    const PixelCell& cell = cell_of(format);
    const auto cells = [&](int pixels) { return static_cast<std::size_t>((pixels + cell.side - 1) / cell.side); };
    return {.rows = cells(height), .bytes = cells(width) * cell.bytes};
}

TextureSheets read_texture_sheets(const IfsPackage& package)
{
    const std::optional<std::span<const std::uint8_t>> list_file = package.find(directory, "texturelist.xml");
    if (!list_file) {
        return {};
    }
    const kbin::Node list = kbin::parse(*list_file);
    SheetReader reader(package, list.attribute("compress") == "avslz");
    for (const kbin::Node& texture : list.children) {
        reader.read(texture);
    }
    return reader.take();
}

}
