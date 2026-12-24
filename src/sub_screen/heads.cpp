#include "sub_screen/heads.h"

#include <algorithm>

namespace dilemma::sub_screen {

namespace {

constexpr D3DDISPLAYMODE panel_mode{.Width = 1920, .Height = 1080, .RefreshRate = 60, .Format = D3DFMT_X8R8G8B8};
constexpr std::size_t main_and_sub = 2;

D3DPRESENT_PARAMETERS unused_head(const D3DPRESENT_PARAMETERS& main)
{
    D3DPRESENT_PARAMETERS parameters = main;
    parameters.BackBufferWidth = 0;
    parameters.BackBufferHeight = 0;
    parameters.BackBufferFormat = D3DFMT_UNKNOWN;
    parameters.BackBufferCount = 0;
    parameters.hDeviceWindow = nullptr;
    parameters.FullScreen_RefreshRateInHz = 0;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    return parameters;
}

}

D3DDISPLAYMODE sub_head_mode(std::span<const D3DDISPLAYMODE> offered, const D3DDISPLAYMODE& desktop)
{
    const bool has_panel_mode = std::ranges::any_of(offered, [](const D3DDISPLAYMODE& mode) {
        return mode.Width == panel_mode.Width && mode.Height == panel_mode.Height
            && mode.RefreshRate == panel_mode.RefreshRate;
    });
    return has_panel_mode ? panel_mode : desktop;
}

D3DPRESENT_PARAMETERS sub_head_parameters(const D3DPRESENT_PARAMETERS& main, const SubHead& head)
{
    D3DPRESENT_PARAMETERS parameters = main;
    parameters.BackBufferWidth = head.mode.Width;
    parameters.BackBufferHeight = head.mode.Height;
    parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow = head.window;
    parameters.FullScreen_RefreshRateInHz = main.Windowed != FALSE ? 0 : head.mode.RefreshRate;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    return parameters;
}

std::vector<D3DPRESENT_PARAMETERS> group_parameters(const D3DPRESENT_PARAMETERS& main, const SubHead& head, UINT heads)
{
    std::vector<D3DPRESENT_PARAMETERS> parameters{main, sub_head_parameters(main, head)};
    parameters.resize(std::max<std::size_t>(heads, main_and_sub), unused_head(main));
    return parameters;
}

std::vector<D3DDISPLAYMODEEX> group_modes(const D3DDISPLAYMODEEX& main, const D3DDISPLAYMODE& sub, UINT heads)
{
    const D3DDISPLAYMODEEX second{.Size = sizeof(D3DDISPLAYMODEEX),
        .Width = sub.Width,
        .Height = sub.Height,
        .RefreshRate = sub.RefreshRate,
        .Format = sub.Format,
        .ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE};
    std::vector<D3DDISPLAYMODEEX> modes{main, second};
    modes.resize(std::max<std::size_t>(heads, main_and_sub), D3DDISPLAYMODEEX{.Size = sizeof(D3DDISPLAYMODEEX)});
    return modes;
}

}
