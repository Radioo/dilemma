#include "features/afp_frame_passes.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

namespace {

using dilemma::afp_frame_passes::FramePasses;
using dilemma::afp_frame_passes::LayerAdvance;
using dilemma::afp_frame_passes::PassAdvance;

constexpr float fps = 60.0f;
constexpr float half_frame = 1.0f / 120.0f;
constexpr std::uintptr_t layer = 0x1000;

bool crosses(const PassAdvance& pass, float speed)
{
    return std::fabs(pass.dt * speed) + pass.accumulator >= 1.0f / fps;
}

float after(const PassAdvance& pass, float speed)
{
    const float sum = std::fabs(pass.dt * speed) + pass.accumulator;
    return sum >= 1.0f / fps ? sum - 1.0f / fps : sum;
}

LayerAdvance moving(float accumulator, std::uint64_t update)
{
    return {.layer = layer, .timing = {.fps = fps, .accumulator = accumulator}, .dt = half_frame, .update = update};
}

}

TEST_CASE("a layer half a frame from its next frame does not reach it on the update before a frame starts")
{
    FramePasses passes;
    const float accumulator = half_frame;
    const PassAdvance first = passes.plan(moving(accumulator, 101));
    CHECK_FALSE(crosses(first, 1.0f));
    const float between = after(first, 1.0f);
    const PassAdvance last = passes.plan(moving(between, 102));
    CHECK(crosses(last, 1.0f));
}

TEST_CASE("a layer in step with the frames moves half a frame on each update")
{
    FramePasses passes;
    const PassAdvance first = passes.plan(moving(0.0f, 101));
    CHECK(first.dt == half_frame);
    const PassAdvance last = passes.plan(moving(after(first, 1.0f), 102));
    CHECK(last.dt == half_frame);
    CHECK(crosses(last, 1.0f));
}

TEST_CASE("a layer that first moves on the update a frame starts on moves the whole frame there")
{
    FramePasses passes;
    const PassAdvance last = passes.plan(moving(0.0f, 102));
    CHECK(last.dt == 2.0f * half_frame);
    CHECK(crosses(last, 1.0f));
}

TEST_CASE("a layer stopped on the update a frame starts on gives back what it moved on the update before")
{
    FramePasses passes;
    const PassAdvance first = passes.plan(moving(0.0f, 101));
    LayerAdvance stopped = moving(after(first, 1.0f), 102);
    stopped.timing.frozen = true;
    const PassAdvance last = passes.plan(stopped);
    CHECK(last.accumulator == 0.0f);
}

TEST_CASE("a layer that skips the update a frame starts on keeps the time it moved before")
{
    FramePasses passes;
    const PassAdvance first = passes.plan(moving(0.0f, 101));
    const float between = after(first, 1.0f);
    const PassAdvance later = passes.plan(moving(between, 104));
    CHECK(later.dt == 2.0f * half_frame);
    CHECK(later.accumulator == between);
}

TEST_CASE("a layer at double speed still moves one whole frame of time per frame")
{
    FramePasses passes;
    LayerAdvance fast = moving(0.0f, 101);
    fast.timing.speed = 2.0f;
    const PassAdvance first = passes.plan(fast);
    CHECK_FALSE(crosses(first, 2.0f));
    fast.timing.accumulator = after(first, 2.0f);
    fast.update = 102;
    const PassAdvance last = passes.plan(fast);
    CHECK(std::fabs((first.dt + last.dt) - 2.0f * half_frame) < 1e-6f);
}

TEST_CASE("a layer a rounding error short of its next frame holds still until the frame starts")
{
    FramePasses passes;
    const float accumulator = std::nextafter(1.0f / fps, 0.0f);
    const PassAdvance first = passes.plan(moving(accumulator, 101));
    CHECK(first.dt == 0.0f);
    const PassAdvance last = passes.plan(moving(accumulator, 102));
    CHECK(last.dt == 2.0f * half_frame);
    CHECK(crosses(last, 1.0f));
}
