#pragma once

#include <string>
#include <vector>

namespace dilemma {

struct NoteLine {
    int depth = 0;
    bool bullet = false;
    std::string text;

    bool operator==(const NoteLine&) const = default;
};

[[nodiscard]] std::vector<NoteLine> plain_note_lines(const std::string& markdown);

}
