#include "games/vivid_wave/text_atlas.h"

#include "core/memory.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <d3d9.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>

namespace dilemma::vivid_wave::text_atlas {

namespace {

using Microsoft::WRL::ComPtr;

constexpr CodeSite opened_for_writing{0x60B7A5, {0xFF, 0x90, 0x98, 0x00, 0x00}};
constexpr std::uintptr_t after_opening = 0x60B7AB;
constexpr CodeSite written{0x60B749, {0xFF, 0x90, 0xA0, 0x00, 0x00}};
constexpr std::uintptr_t after_writing = 0x60B74F;
constexpr CodeSite released{0x60B7D2, {0x48, 0x8B, 0x01, 0xFF, 0x50}};

constexpr Field<LONG> atlas_row_top{0x14};
constexpr Field<LONG> atlas_row_height{0x18};

struct Mirror {
    ComPtr<IDirect3DTexture9> copy;
    D3DSURFACE_DESC size{};
    LONG first_new_row = 0;
    bool open = false;
};

std::map<IDirect3DTexture9*, Mirror> g_mirrors;

Mirror make_mirror(IDirect3DTexture9* atlas)
{
    Mirror mirror;
    ComPtr<IDirect3DDevice9> device;
    if (SUCCEEDED(atlas->GetLevelDesc(0, &mirror.size)) && SUCCEEDED(atlas->GetDevice(&device))) {
        device->CreateTexture(
            mirror.size.Width, mirror.size.Height, 1, 0, mirror.size.Format, D3DPOOL_SYSTEMMEM, &mirror.copy, nullptr);
    }
    return mirror;
}

Mirror& mirror_of(IDirect3DTexture9* atlas)
{
    const auto known = g_mirrors.find(atlas);
    return known != g_mirrors.end() ? known->second : g_mirrors.emplace(atlas, make_mirror(atlas)).first->second;
}

void on_opened_for_writing(safetyhook::Context& ctx)
{
    Mirror& mirror = mirror_of(static_cast<IDirect3DTexture9*>(pointer_at(ctx.rcx)));
    auto* const locked = static_cast<D3DLOCKED_RECT*>(pointer_at(ctx.r8));
    if (!mirror.copy || FAILED(mirror.copy->LockRect(0, locked, nullptr, D3DLOCK_NO_DIRTY_UPDATE))) {
        return;
    }
    mirror.first_new_row = atlas_row_top.get(ctx.rbx);
    mirror.open = true;
    ctx.rax = D3D_OK;
    ctx.rip = game::address(after_opening);
}

RECT new_rows(const Mirror& mirror, std::uintptr_t font_texture)
{
    const LONG last_top = atlas_row_top.get(font_texture);
    const auto width = static_cast<LONG>(mirror.size.Width);
    const auto height = static_cast<LONG>(mirror.size.Height);
    if (last_top < mirror.first_new_row) {
        return {0, 0, width, height};
    }
    const LONG bottom = last_top + atlas_row_height.get(font_texture);
    return {0, mirror.first_new_row, width, std::min(bottom, height)};
}

void upload(const Mirror& mirror, IDirect3DTexture9* atlas, const RECT& rows)
{
    ComPtr<IDirect3DDevice9> device;
    if (rows.top < rows.bottom && SUCCEEDED(atlas->GetDevice(&device))) {
        mirror.copy->AddDirtyRect(&rows);
        device->UpdateTexture(mirror.copy.Get(), atlas);
    }
}

void on_written(safetyhook::Context& ctx)
{
    auto* const atlas = static_cast<IDirect3DTexture9*>(pointer_at(ctx.rcx));
    Mirror& mirror = mirror_of(atlas);
    if (!mirror.open) {
        return;
    }
    mirror.open = false;
    mirror.copy->UnlockRect(0);
    upload(mirror, atlas, new_rows(mirror, ctx.rbx));
    ctx.rax = D3D_OK;
    ctx.rip = game::address(after_writing);
}

void on_released(safetyhook::Context& ctx)
{
    g_mirrors.erase(static_cast<IDirect3DTexture9*>(pointer_at(ctx.rcx)));
}

constexpr std::array hooks{
    CodeHook{opened_for_writing, on_opened_for_writing},
    CodeHook{written, on_written},
    CodeHook{released, on_released},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
