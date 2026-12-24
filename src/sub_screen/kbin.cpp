#include "sub_screen/kbin.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace dilemma::sub_screen::kbin {

namespace {

constexpr std::uint8_t magic = 0xA0;
constexpr std::uint8_t packed_names = 0x42;
constexpr std::size_t header_size = 8;
constexpr std::size_t length_size = 4;
constexpr std::size_t slot_size = 4;

constexpr std::uint8_t node_end = 0xFE;
constexpr std::uint8_t attribute_type = 46;
constexpr std::uint8_t array_flag = 0x40;
constexpr std::uint8_t type_mask = 0x3F;
constexpr std::uint8_t binary_type = 10;
constexpr std::uint8_t text_type = 11;

constexpr std::array<std::uint8_t, 57> value_sizes{0, 0, 1, 1, 2, 2, 4, 4, 8, 8, 0, 0, 4, 4, 4, 8, 2, 2, 4, 4, 8, 8, 16,
    16, 8, 16, 3, 3, 6, 6, 12, 12, 24, 24, 12, 24, 4, 4, 8, 8, 16, 16, 32, 32, 16, 32, 0, 0, 16, 16, 16, 16, 1, 2, 3, 4,
    16};

constexpr std::string_view name_letters = "0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz";
constexpr unsigned name_letter_bits = 6;
constexpr unsigned name_letter_mask = 0x3F;
constexpr std::uint8_t name_length_bias = 0x3F;

constexpr std::size_t padded(std::size_t size)
{
    return (size + slot_size - 1) & ~(slot_size - 1);
}

class NodeReader {
public:
    NodeReader(ByteView bytes, bool packed) : m_bytes(bytes), m_packed(packed) {}

    Node read_root() { return read_node(next()); }

private:
    std::uint8_t next() { return m_bytes.u8(m_at++); }

    std::string read_packed_name(std::size_t length)
    {
        std::string name;
        unsigned held = 0;
        unsigned held_bits = 0;
        while (name.size() < length) {
            if (held_bits < name_letter_bits) {
                held = (held << units::bits_per_byte) | next();
                held_bits += units::bits_per_byte;
            }
            held_bits -= name_letter_bits;
            name.push_back(name_letters[(held >> held_bits) & name_letter_mask]);
        }
        return name;
    }

    std::string read_name()
    {
        const std::uint8_t length = next();
        if (m_packed) {
            return read_packed_name(length);
        }
        const std::span<const std::uint8_t> letters = m_bytes.bytes(m_at, length - name_length_bias);
        m_at += letters.size();
        return {letters.begin(), letters.end()};
    }

    Node read_node(std::uint8_t type)
    {
        Node node{.name = read_name(), .type = type};
        for (std::uint8_t part = next(); part != node_end; part = next()) {
            if (part == attribute_type) {
                node.attributes.push_back({.name = read_name()});
            } else {
                node.children.push_back(read_node(part));
            }
        }
        std::ranges::stable_sort(node.attributes, {}, &Attribute::name);
        return node;
    }

    ByteView m_bytes;
    std::size_t m_at = 0;
    bool m_packed;
};

class ValueReader {
public:
    explicit ValueReader(ByteView bytes) : m_bytes(bytes) {}

    void read_into(Node& node)
    {
        node.value = read_value(node.type);
        for (Attribute& attribute : node.attributes) {
            const std::vector<std::uint8_t> text = read_sized();
            attribute.text.assign(text.begin(), std::ranges::find(text, std::uint8_t{0}));
        }
        for (Node& child : node.children) {
            read_into(child);
        }
    }

private:
    struct SharedSlot {
        std::size_t at = 0;
        std::size_t used = 0;
    };

    std::vector<std::uint8_t> read_value(std::uint8_t type)
    {
        const std::uint8_t base = type & type_mask;
        if ((type & array_flag) != 0 || base == binary_type || base == text_type) {
            return read_sized();
        }
        const std::size_t size = value_sizes.at(base);
        if (size == 0) {
            return {};
        }
        if (size <= sizeof(std::uint16_t)) {
            return read_shared(size == 1 ? m_bytes_slot : m_words_slot, size);
        }
        return take(size);
    }

    std::vector<std::uint8_t> read_shared(SharedSlot& slot, std::size_t size)
    {
        if (slot.used == 0) {
            slot.at = m_at;
            m_at += slot_size;
        }
        const std::span<const std::uint8_t> value = m_bytes.bytes(slot.at + slot.used, size);
        slot.used = (slot.used + size) % slot_size;
        return {value.begin(), value.end()};
    }

    std::vector<std::uint8_t> read_sized()
    {
        const std::size_t size = m_bytes.u32(m_at);
        m_at += length_size;
        return take(size);
    }

    std::vector<std::uint8_t> take(std::size_t size)
    {
        const std::span<const std::uint8_t> value = m_bytes.bytes(m_at, size);
        m_at += padded(size);
        return {value.begin(), value.end()};
    }

    ByteView m_bytes;
    std::size_t m_at = 0;
    SharedSlot m_bytes_slot;
    SharedSlot m_words_slot;
};

}

const Node* Node::child(std::string_view child_name) const
{
    const auto found = std::ranges::find(children, child_name, &Node::name);
    return found == children.end() ? nullptr : &*found;
}

std::string Node::attribute(std::string_view attribute_name) const
{
    const auto found = std::ranges::find(attributes, attribute_name, &Attribute::name);
    return found == attributes.end() ? std::string{} : found->text;
}

Node parse(std::span<const std::uint8_t> bytes)
{
    const ByteView all(bytes);
    if (all.u8(0) != magic) {
        throw BadData("not a binary XML document");
    }
    const std::size_t nodes_size = all.u32(length_size);
    NodeReader nodes(all.part(header_size, nodes_size), all.u8(1) == packed_names);
    Node root = nodes.read_root();
    const std::size_t values_length_at = header_size + nodes_size;
    ValueReader values(all.part(values_length_at + length_size, all.u32(values_length_at)));
    values.read_into(root);
    return root;
}

}
