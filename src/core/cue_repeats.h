#pragma once

#include <cstdint>
#include <map>
#include <utility>

namespace dilemma {

class CueRepeats {
public:
    [[nodiscard]] bool repeated(std::uintptr_t cue, int clip, std::int32_t frame, std::uint64_t update);

private:
    struct Seen {
        std::uint64_t update = 0;
        std::uint64_t shown_since = 0;
        std::int32_t frame = -1;
        bool repeat = false;
    };

    std::map<std::pair<std::uintptr_t, int>, Seen> m_seen;
};

}
