#include "games/vivid_wave/text_lines.h"

#include "core/memory.h"

#include <cstdint>

namespace dilemma::vivid_wave::text_lines {

namespace {

constexpr Field<std::uint32_t> vertex_count{0x278};
constexpr Field<std::uintptr_t> nodes{0x298};
constexpr Field<std::int32_t> first_list{0x2A0};
constexpr Field<std::int32_t> first_free_node{0x2AC};
constexpr Field<std::int32_t> nodes_in_lists{0x2B0};
constexpr Field<std::int32_t> list_count{0x2B4};
constexpr std::uintptr_t node_size = 24;

namespace node {
constexpr Field<std::int32_t> next{0};
constexpr Field<std::int32_t> previous{4};
constexpr Field<std::uint8_t> taken{8};
constexpr Field<std::uint8_t> in_list{9};
constexpr Field<std::uintptr_t> line{16};
}

constexpr Field<std::uint32_t> line_first_vertex{68};

std::uintptr_t node_at(std::uintptr_t font, std::int32_t index)
{
    return nodes.get(font) + static_cast<std::uintptr_t>(index) * node_size;
}

void free_node(std::uintptr_t font, std::int32_t index)
{
    const std::uintptr_t freed = node_at(font, index);
    const std::int32_t next = node::next.get(freed);
    const std::int32_t previous = node::previous.get(freed);
    node::previous.set(node_at(font, next), previous);
    node::next.set(node_at(font, previous), next);
    node::line.set(freed, 0);
    node::previous.set(freed, 0);
    node::in_list.set(freed, 0);
    node::taken.set(freed, 0);
    node::next.set(freed, first_free_node.get(font));
    first_free_node.set(font, index);
    nodes_in_lists.set(font, nodes_in_lists.get(font) - 1);
}

void remove_from_list(std::uintptr_t font, std::int32_t head, std::uint32_t first_vertex)
{
    std::int32_t index = node::next.get(node_at(font, head));
    while (index > 0 && index < first_list.get(font)) {
        const std::uintptr_t entry = node_at(font, index);
        const std::int32_t next = node::next.get(entry);
        if (line_first_vertex.get(node::line.get(entry)) >= first_vertex) {
            free_node(font, index);
        }
        index = next;
    }
}

}

std::uint32_t vertices(std::uintptr_t font)
{
    return vertex_count.get(font);
}

void remove_from(std::uintptr_t font, std::uint32_t first_vertex)
{
    const std::int32_t first = first_list.get(font);
    for (std::int32_t list = 0; list < list_count.get(font); ++list) {
        remove_from_list(font, first + list, first_vertex);
    }
    vertex_count.set(font, first_vertex);
}

}
