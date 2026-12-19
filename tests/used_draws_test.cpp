#include "core/memory.h"
#include "core/used_draws.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>

using dilemma::address_of;
using dilemma::UsedDraws;

namespace {

constexpr std::uint32_t quads = 3;

std::uint32_t g_queued = 0;

void draw(UsedDraws& draws)
{
    draws.drawn({.address = address_of(&g_queued), .queued = g_queued, .used = 0});
    g_queued = 0;
}

}

TEST_CASE("what a frame's draw used up is there again for the extra draw", "[used_draws]")
{
    UsedDraws draws;
    draws.start_frame();
    g_queued = quads;
    draw(draws);
    draws.give_back();
    CHECK(g_queued == quads);
}

TEST_CASE("what was queued again since the draw is kept", "[used_draws]")
{
    UsedDraws draws;
    draws.start_frame();
    g_queued = quads;
    draw(draws);
    g_queued = 1;
    draws.give_back();
    CHECK(g_queued == 1);
    draws.take_back();
    CHECK(g_queued == 1);
}

TEST_CASE("what the extra draw skipped is not left for the next frame", "[used_draws]")
{
    UsedDraws draws;
    draws.start_frame();
    g_queued = quads;
    draw(draws);
    draws.give_back();
    draws.take_back();
    CHECK(g_queued == 0);
}

TEST_CASE("a new frame and a freed block forget earlier draws", "[used_draws]")
{
    UsedDraws draws;
    g_queued = quads;
    draw(draws);
    draws.start_frame();
    draws.give_back();
    CHECK(g_queued == 0);

    g_queued = quads;
    draw(draws);
    draws.forget_freed(address_of(&g_queued), sizeof(g_queued));
    draws.give_back();
    CHECK(g_queued == 0);
}
