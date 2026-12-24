#include "sub_screen/heads.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <vector>

using dilemma::sub_screen::group_parameters;
using dilemma::sub_screen::sub_head_mode;
using dilemma::sub_screen::sub_head_parameters;

namespace {

D3DPRESENT_PARAMETERS booth_full_screen()
{
    D3DPRESENT_PARAMETERS main{};
    main.BackBufferWidth = 720;
    main.BackBufferHeight = 1280;
    main.BackBufferFormat = D3DFMT_X8R8G8B8;
    main.BackBufferCount = 2;
    main.SwapEffect = D3DSWAPEFFECT_DISCARD;
    main.FullScreen_RefreshRateInHz = 120;
    return main;
}

constexpr D3DDISPLAYMODE panel_mode{.Width = 1920, .Height = 1080, .RefreshRate = 60, .Format = D3DFMT_X8R8G8B8};
constexpr D3DDISPLAYMODE other_mode{.Width = 1280, .Height = 800, .RefreshRate = 75, .Format = D3DFMT_X8R8G8B8};

}

TEST_CASE("the second head runs at 1920x1080 and 60 Hz when its monitor offers that, as in SDVX 7", "[heads]")
{
    constexpr std::array offered{other_mode, panel_mode};
    const D3DDISPLAYMODE mode = sub_head_mode(offered, other_mode);
    CHECK(mode.Width == 1920);
    CHECK(mode.Height == 1080);
    CHECK(mode.RefreshRate == 60);
}

TEST_CASE("a second monitor without 1920x1080 at 60 Hz keeps its desktop mode", "[heads]")
{
    constexpr std::array offered{other_mode};
    const D3DDISPLAYMODE mode = sub_head_mode(offered, other_mode);
    CHECK(mode.Width == 1280);
    CHECK(mode.Height == 800);
    CHECK(mode.RefreshRate == 75);
}

TEST_CASE("the second head never waits for its monitor", "[heads]")
{
    const D3DPRESENT_PARAMETERS sub = sub_head_parameters(booth_full_screen(), {.mode = panel_mode});
    CHECK(sub.BackBufferWidth == 1920);
    CHECK(sub.BackBufferHeight == 1080);
    CHECK(sub.BackBufferCount == 1);
    CHECK(sub.FullScreen_RefreshRateInHz == 60);
    CHECK(sub.PresentationInterval == D3DPRESENT_INTERVAL_IMMEDIATE);
}

TEST_CASE("a second head in a window asks for no refresh rate", "[heads]")
{
    D3DPRESENT_PARAMETERS main = booth_full_screen();
    main.Windowed = TRUE;
    CHECK(sub_head_parameters(main, {.mode = panel_mode}).FullScreen_RefreshRateInHz == 0);
}

TEST_CASE("every head of the group gets parameters and the ones after the second stay unused", "[heads]")
{
    const std::vector<D3DPRESENT_PARAMETERS> heads = group_parameters(booth_full_screen(), {.mode = panel_mode}, 3);
    REQUIRE(heads.size() == 3);
    CHECK(heads[0].BackBufferWidth == 720);
    CHECK(heads[0].FullScreen_RefreshRateInHz == 120);
    CHECK(heads[1].BackBufferWidth == 1920);
    CHECK(heads[2].BackBufferWidth == 0);
    CHECK(heads[2].BackBufferHeight == 0);
    CHECK(heads[2].BackBufferCount == 0);
    CHECK(heads[2].FullScreen_RefreshRateInHz == 0);
}
