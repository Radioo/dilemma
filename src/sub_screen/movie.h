#pragma once

#include "core/afp_math.h"

#include <cstddef>
#include <cstdint>
#include <flat_map>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace dilemma::sub_screen {

struct Point {
    float x = 0.0F;
    float y = 0.0F;

    bool operator==(const Point&) const = default;
};

struct Box {
    float left = 0.0F;
    float top = 0.0F;
    float right = 0.0F;
    float bottom = 0.0F;

    bool operator==(const Box&) const = default;
};

struct Stop {
    bool operator==(const Stop&) const = default;
};

struct GotoAndPlay {
    std::string label;
    int frame = 0;

    bool operator==(const GotoAndPlay&) const = default;
};

struct SetMask {
    Box area;

    bool operator==(const SetMask&) const = default;
};

using Command = std::variant<Stop, GotoAndPlay, SetMask>;
using Commands = std::vector<Command>;

struct Placement {
    std::uint16_t depth = 0;
    std::uint16_t end_frame = 0;
    bool update = false;
    std::optional<std::uint16_t> character;
    std::string name;
    std::optional<afp_math::Matrix> matrix;
    std::optional<afp_math::Channels> color;
    std::optional<Point> origin;
    std::optional<std::uint8_t> blend;
    Commands on_load;
};

struct Removal {
    std::uint16_t depth = 0;
};

using Step = std::variant<Placement, Removal, Commands>;

struct Clip {
    std::vector<std::vector<Step>> frames;
    std::flat_map<std::string, int, std::less<>> labels;
};

struct Movie {
    std::string name;
    Point middle;
    std::vector<std::uint16_t> shapes;
    std::flat_map<std::uint16_t, std::string> images;
    std::flat_map<std::uint16_t, Clip> sprites;
    Clip root;
};

[[nodiscard]] Movie read_movie(std::span<const std::uint8_t> file);

}
