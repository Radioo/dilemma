#include "core/song_watch.h"

namespace dilemma {

bool SongWatch::in_song(bool playing_flag, std::int32_t scene)
{
    if (!playing_flag) {
        m_scene.reset();
        m_left = false;
        return false;
    }
    if (!m_scene) {
        m_scene = scene;
    }
    m_left = m_left || scene != *m_scene;
    return !m_left;
}

}
