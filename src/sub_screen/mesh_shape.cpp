#include "sub_screen/mesh_shape.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"

#include <cstddef>

namespace dilemma::sub_screen {

namespace {

constexpr std::uint32_t magic = 0x47453244;

namespace header {
constexpr std::size_t vertex_count = 20;
constexpr std::size_t uv_count = 22;
constexpr std::size_t name_count = 26;
constexpr std::size_t primitive_count = 28;
constexpr std::size_t vertices = 32;
constexpr std::size_t uvs = 36;
constexpr std::size_t names = 44;
constexpr std::size_t primitives = 48;
}

namespace primitive {
constexpr std::size_t flags = 1;
constexpr std::size_t texture = 2;
constexpr std::size_t color = 8;
constexpr std::uint8_t textured = 0x2;
constexpr std::uint8_t colored = 0x8;
constexpr std::uint8_t image_relative = 0x40;
}

constexpr std::size_t point_size = 8;
constexpr std::size_t second_axis = 4;
constexpr std::size_t name_offset_size = 4;
constexpr std::uint16_t corner_count = 4;

void read_corners(const ByteView& file, bool textured, MeshShape& shape)
{
    const std::size_t vertices = file.u32(header::vertices);
    const std::size_t uvs = file.u32(header::uvs);
    for (std::size_t corner = 0; corner < shape.corners.size(); ++corner) {
        ShapePoint& point = shape.corners[corner];
        const std::size_t vertex_at = vertices + corner * point_size;
        point.x = file.f32(vertex_at);
        point.y = file.f32(vertex_at + second_axis);
        if (textured) {
            const std::size_t uv_at = uvs + corner * point_size;
            point.u = file.f32(uv_at);
            point.v = file.f32(uv_at + second_axis);
        }
    }
}

}

MeshShape read_mesh_shape(std::span<const std::uint8_t> bytes)
{
    const ByteView file(bytes);
    if (file.u32(0) != magic) {
        throw BadData("not a mesh shape");
    }
    if (file.u16(header::vertex_count) != corner_count || file.u16(header::primitive_count) != 1) {
        throw BadData("a mesh shape that is not a rectangle");
    }
    const std::size_t record = file.u32(header::primitives);
    const std::uint8_t flags = file.u8(record + primitive::flags);
    const bool textured = (flags & primitive::textured) != 0 && file.u16(header::uv_count) >= corner_count
        && file.u16(header::name_count) != 0;
    MeshShape shape{.image_relative = (flags & primitive::image_relative) != 0};
    read_corners(file, textured, shape);
    if (textured) {
        const std::size_t name = file.u8(record + primitive::texture);
        shape.image = file.text(file.u32(file.u32(header::names) + name * name_offset_size));
    }
    if ((flags & primitive::colored) != 0) {
        for (std::size_t channel = 0; channel < shape.color.size(); ++channel) {
            shape.color[channel]
                = static_cast<float>(file.u8(record + primitive::color + channel)) / units::low_byte_mask;
        }
    }
    return shape;
}

}
