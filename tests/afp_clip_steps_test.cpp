#include "core/afp_clip_steps.h"
#include "support/afp_timeline.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <optional>

namespace {

using dilemma::afp_clip_steps::ClipState;
using dilemma::afp_clip_steps::ClipSteps;
using dilemma::afp_clip_steps::next_frame_steps;
using dilemma::afp_frame_tags::Step;
using namespace dilemma::afp_timeline_support;

constexpr float frame_time = 1.0f / 60.0f;
constexpr std::uintptr_t clip = 0x1000;
constexpr int scripted_frame = 5;
constexpr int frames = 10;

class Playback {
public:
    Playback()
    {
        for (int frame = 0; frame < frames; ++frame) {
            m_timeline.frame();
            if (frame == scripted_frame) {
                m_timeline.tag(script_tag, Record{}.add(0));
            }
        }
        m_tags = m_timeline.descriptor();
    }

    [[nodiscard]] ClipState at(int frame) const { return {.clip = clip, .tags = m_tags, .frame = frame}; }
    [[nodiscard]] std::optional<Step> next(const ClipState& now, int steps) { return m_clips.next(now, steps); }
    void replace_clip() { m_clips.forget(clip); }
    [[nodiscard]] bool moves_at(int frame)
    {
        m_update += 2;
        m_clips.start_update(m_update);
        return m_clips.next(at(frame), 1).has_value();
    }

private:
    ClipSteps m_clips;
    Timeline m_timeline;
    std::uintptr_t m_tags = 0;
    std::uint64_t m_update = 1;
};

}

TEST_CASE("a 60 fps layer steps once in every frame")
{
    CHECK(next_frame_steps({.fps = 60.0f}, frame_time) == 1);
    CHECK(next_frame_steps({.fps = 60.0f, .speed = 2.0f}, frame_time) == 2);
    CHECK(next_frame_steps({.fps = 60.0f}, 2.0f * frame_time) == 2);
}

TEST_CASE("a 30 fps layer steps in every second frame")
{
    CHECK(next_frame_steps({.fps = 30.0f}, frame_time) == 0);
    CHECK(next_frame_steps({.fps = 30.0f, .accumulator = frame_time}, frame_time) == 1);
}

TEST_CASE("a layer that does not move forward does not step")
{
    CHECK(next_frame_steps({.fps = 60.0f, .speed = 0.0f}, frame_time) == 0);
    CHECK(next_frame_steps({.fps = 60.0f, .speed = -1.0f}, frame_time) == 0);
    CHECK(next_frame_steps({.fps = 60.0f, .advances = false}, frame_time) == 0);
    CHECK(next_frame_steps({.fps = 0.0f}, frame_time) == 0);
}

TEST_CASE("a clip steps to its next frame unless it is stopped or at its end")
{
    Playback play;
    const Step step = play.next(play.at(2), 1).value_or(Step{});
    CHECK(step.frame == 2);
    CHECK(step.frames == 1);
    CHECK_FALSE(play.next(play.at(frames - 1), 1));
    CHECK_FALSE(play.next(play.at(2), 0));
    ClipState stopped = play.at(2);
    stopped.stopped = true;
    CHECK_FALSE(play.next(stopped, 1));
}

TEST_CASE("a step into a script holds until the clip has been seen to step through it")
{
    Playback play;
    CHECK(play.moves_at(3));
    CHECK_FALSE(play.moves_at(4));
    CHECK(play.moves_at(5));
    CHECK(play.moves_at(4));
    CHECK(play.moves_at(0));
    CHECK_FALSE(play.moves_at(4));
}

TEST_CASE("a jump the game makes does not hold the animation")
{
    Playback play;
    CHECK(play.moves_at(1));
    CHECK(play.moves_at(7));
    CHECK(play.moves_at(8));
    CHECK(play.moves_at(1));
}

TEST_CASE("a clip the game keeps on one frame holds until it moves again")
{
    Playback play;
    CHECK(play.moves_at(1));
    CHECK_FALSE(play.moves_at(1));
    CHECK_FALSE(play.moves_at(1));
    CHECK(play.moves_at(2));
}

TEST_CASE("a clip the game moves by hand in every frame holds")
{
    Playback play;
    CHECK(play.moves_at(0));
    CHECK(play.moves_at(2));
    CHECK_FALSE(play.moves_at(6));
    CHECK_FALSE(play.moves_at(8));
}

TEST_CASE("a layer the game steps itself moves without a prediction to settle")
{
    Playback play;
    ClipState driven = play.at(1);
    driven.moved_by_game = true;
    CHECK(play.next(driven, 1));
    driven.frame = 4;
    CHECK(play.next(driven, 1));
    CHECK_FALSE(play.next(driven, 0));
}

TEST_CASE("drawing a clip twice in one update gives the same answer")
{
    Playback play;
    CHECK(play.moves_at(1));
    CHECK_FALSE(play.moves_at(1));
    CHECK_FALSE(play.next(play.at(1), 1));
}

TEST_CASE("a new clip at the same address starts without the old one's history")
{
    Playback play;
    CHECK(play.moves_at(1));
    play.replace_clip();
    CHECK(play.moves_at(1));
}
