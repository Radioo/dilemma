#include "core/vertex_colors.h"

namespace dilemma {

namespace {

constexpr std::uintptr_t vertex_size = 0x1C;
constexpr Field<std::uint32_t> vertex_color{0x10};
constexpr std::uint32_t alpha_bits = 0xFF000000;

}

QuadColors QuadColors::of(std::uintptr_t vertices)
{
    QuadColors colors;
    for (std::size_t corner = 0; corner < corners; ++corner) {
        colors.m_colors.at(corner) = vertex_color.get(vertices + (corner * vertex_size));
    }
    return colors;
}

void QuadColors::put_back_with_new_alpha(std::uintptr_t vertices) const
{
    for (std::size_t corner = 0; corner < corners; ++corner) {
        const std::uintptr_t vertex = vertices + (corner * vertex_size);
        const std::uint32_t alpha = vertex_color.get(vertex) & alpha_bits;
        vertex_color.set(vertex, (m_colors.at(corner) & ~alpha_bits) | alpha);
    }
}

}
