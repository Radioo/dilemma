#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen::kbin {

struct Attribute {
    std::string name;
    std::string text;
};

struct Node {
    std::string name;
    std::uint8_t type = 0;
    std::vector<std::uint8_t> value;
    std::vector<Attribute> attributes;
    std::vector<Node> children;

    [[nodiscard]] const Node* child(std::string_view child_name) const;
    [[nodiscard]] std::string attribute(std::string_view attribute_name) const;
};

[[nodiscard]] Node parse(std::span<const std::uint8_t> bytes);

}
