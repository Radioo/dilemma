#pragma once

#include <cstdint>
#include <optional>

namespace dilemma {

class SongWatch {
public:
    [[nodiscard]] bool in_song(bool playing_flag, std::int32_t scene);

private:
    std::optional<std::int32_t> m_scene;
    bool m_left = false;
};

}
