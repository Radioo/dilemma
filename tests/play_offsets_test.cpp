#include "features/play_offsets.h"

#include <catch2/catch_test_macros.hpp>

namespace play_offsets = dilemma::play_offsets;

namespace {

play_offsets::Keypad with(std::size_t key)
{
    play_offsets::Keypad keys{};
    keys[key] = 1;
    return keys;
}

void press(std::size_t key, bool audio_editable = true)
{
    play_offsets::read_keypad(with(key), true, audio_editable);
    play_offsets::read_keypad({}, true, audio_editable);
}

}

TEST_CASE("8 and 2 step the audio offset, 9 and 3 the video offset, one millisecond a press")
{
    play_offsets::set({});
    press(8);
    press(8);
    press(3);
    CHECK(play_offsets::value(play_offsets::audio) == 2);
    CHECK(play_offsets::value(play_offsets::video) == -1);
    press(2);
    press(2);
    press(9);
    CHECK_FALSE(play_offsets::any_set());
}

TEST_CASE("a held key counts once")
{
    play_offsets::set({});
    for (int i = 0; i < 5; ++i) {
        play_offsets::read_keypad(with(9), true, true);
    }
    CHECK(play_offsets::value(play_offsets::video) == 1);
}

TEST_CASE("the offsets stop at 64 ms either way")
{
    play_offsets::set({});
    for (int i = 0; i < 80; ++i) {
        press(9);
    }
    CHECK(play_offsets::value(play_offsets::video) == 64);
}

TEST_CASE("keys do nothing outside editing, and audio keys do nothing while audio cannot be moved")
{
    play_offsets::set({});
    play_offsets::read_keypad(with(9), false, true);
    play_offsets::read_keypad({}, false, true);
    press(8, false);
    CHECK_FALSE(play_offsets::any_set());
}

TEST_CASE("loaded offsets are kept within 64 ms either way")
{
    play_offsets::set({-3, 200});
    CHECK(play_offsets::value(play_offsets::audio) == -3);
    CHECK(play_offsets::value(play_offsets::video) == 64);
    play_offsets::set({});
    CHECK_FALSE(play_offsets::any_set());
}
