#include "games/gravity_wars/map_picture.h"

#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <d3d9.h>
#include <wrl/client.h>

#include <cstdint>

namespace dilemma::gravity_wars::map_picture {

namespace {

using Microsoft::WRL::ComPtr;

constexpr PerEdition<game::Global<IDirect3DDevice9*>> device{.gravity_wars{0x86EC260}, .heavenly_haven{0x87364C0}};
constexpr PerEdition<CodeSite> redraw_requested{
    .gravity_wars{0xF9037, {0xE8, 0x64, 0x62, 0x0A, 0x00}},
    .heavenly_haven{0x1047FD, {0xE8, 0x0E, 0xCB, 0x0D, 0x00}},
};
constexpr PerEdition<CodeSite> picture_destroyed{
    .gravity_wars{0x19F0E3, {0x8B, 0xF1, 0x89, 0x74, 0x24}},
    .heavenly_haven{0x1E1153, {0x8B, 0xF1, 0x89, 0x74, 0x24}},
};
constexpr Field<std::uintptr_t> target{0x8};
constexpr Field<std::uint8_t> redraws{0x10};
constexpr Field<IDirect3DSurface9*> target_surface{0xC};

std::uintptr_t g_picture = 0;
ComPtr<IDirect3DSurface9> g_frame;
bool g_frame_kept = false;
safetyhook::MidHook g_redraw_requested_hook;
safetyhook::MidHook g_picture_destroyed_hook;

void on_redraw_requested(safetyhook::Context& ctx)
{
    g_picture = ctx.eax;
}

void on_picture_destroyed(safetyhook::Context&)
{
    g_picture = 0;
    g_frame_kept = false;
    g_frame.Reset();
}

IDirect3DSurface9* surface()
{
    const std::uintptr_t info = g_picture != 0 ? target.get(g_picture) : 0;
    return info != 0 ? target_surface.get(info) : nullptr;
}

bool copy(IDirect3DSurface9* from, IDirect3DSurface9* to)
{
    return SUCCEEDED(device->get()->StretchRect(from, nullptr, to, nullptr, D3DTEXF_NONE));
}

bool make_frame_copy(IDirect3DSurface9* picture)
{
    if (g_frame) {
        return true;
    }
    D3DSURFACE_DESC desc{};
    return SUCCEEDED(picture->GetDesc(&desc))
        && SUCCEEDED(device->get()->CreateRenderTarget(desc.Width, desc.Height, desc.Format, desc.MultiSampleType,
            desc.MultiSampleQuality, FALSE, &g_frame, nullptr));
}

}

bool install()
{
    if (!game::matches(*redraw_requested) || !game::matches(*picture_destroyed)) {
        return false;
    }
    g_redraw_requested_hook = game::mid_hook_at(*redraw_requested, on_redraw_requested);
    g_picture_destroyed_hook = game::mid_hook_at(*picture_destroyed, on_picture_destroyed);
    return g_redraw_requested_hook && g_picture_destroyed_hook;
}

void start_frame()
{
    g_picture = 0;
}

void redraw_half_a_frame_ahead()
{
    IDirect3DSurface9* const picture = surface();
    g_frame_kept = picture != nullptr && make_frame_copy(picture) && copy(picture, g_frame.Get());
    if (g_frame_kept) {
        redraws.set(g_picture, 1);
    }
}

void restore_frame()
{
    if (g_frame_kept) {
        copy(g_frame.Get(), surface());
        g_frame_kept = false;
    }
}

}
