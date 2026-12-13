#pragma once

namespace dilemma::booth::snd_play {

struct SongObserver {
    void (*before_any)();
    void (*song_begins)();
    void (*song_started)();
};

bool observe_songs(const SongObserver& observer);

}
