#pragma once

#include <windows.h>

#include <d3d9.h>

#include <span>
#include <vector>

namespace dilemma::sub_screen {

struct SubHead {
    HWND window = nullptr;
    D3DDISPLAYMODE mode{};
};

[[nodiscard]] D3DDISPLAYMODE sub_head_mode(std::span<const D3DDISPLAYMODE> offered, const D3DDISPLAYMODE& desktop);
[[nodiscard]] D3DPRESENT_PARAMETERS sub_head_parameters(const D3DPRESENT_PARAMETERS& main, const SubHead& head);
[[nodiscard]] std::vector<D3DPRESENT_PARAMETERS> group_parameters(
    const D3DPRESENT_PARAMETERS& main, const SubHead& head, UINT heads);
[[nodiscard]] std::vector<D3DDISPLAYMODEEX> group_modes(
    const D3DDISPLAYMODEEX& main, const D3DDISPLAYMODE& sub, UINT heads);

}
