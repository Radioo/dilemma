#include "sub_screen/quad_renderer.h"

#include "core/memory.h"

#include "quad_blue_shader.h"
#include "quad_gold_shader.h"
#include "quad_greyed_shader.h"
#include "quad_inked_shader.h"
#include "quad_lettering_shader.h"
#include "quad_magenta_shader.h"
#include "quad_pink_shader.h"
#include "quad_pixel_shader.h"
#include "quad_vertex_shader.h"
#include "quad_whitened_shader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <format>
#include <span>
#include <stdexcept>
#include <utility>

namespace dilemma::sub_screen {

namespace {

using Microsoft::WRL::ComPtr;

constexpr std::array<std::size_t, 6> corner_order{0, 1, 2, 2, 1, 3};
constexpr UINT corners_per_triangle = 3;
constexpr UINT bgra_bytes = 4;
constexpr float clip_range = 2.0F;
constexpr D3DCOLOR black = 0xFF000000;
constexpr DWORD every_channel
    = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA;

constexpr std::array<std::pair<D3DRENDERSTATETYPE, DWORD>, 19> render_states{{
    {D3DRS_ZENABLE, D3DZB_FALSE},
    {D3DRS_ZWRITEENABLE, FALSE},
    {D3DRS_FILLMODE, D3DFILL_SOLID},
    {D3DRS_SHADEMODE, D3DSHADE_GOURAUD},
    {D3DRS_ALPHATESTENABLE, FALSE},
    {D3DRS_CULLMODE, D3DCULL_NONE},
    {D3DRS_ALPHABLENDENABLE, TRUE},
    {D3DRS_SRCBLEND, D3DBLEND_SRCALPHA},
    {D3DRS_BLENDOP, D3DBLENDOP_ADD},
    {D3DRS_SEPARATEALPHABLENDENABLE, FALSE},
    {D3DRS_FOGENABLE, FALSE},
    {D3DRS_STENCILENABLE, FALSE},
    {D3DRS_CLIPPING, TRUE},
    {D3DRS_CLIPPLANEENABLE, 0},
    {D3DRS_LIGHTING, FALSE},
    {D3DRS_COLORWRITEENABLE, every_channel},
    {D3DRS_SCISSORTESTENABLE, TRUE},
    {D3DRS_SRGBWRITEENABLE, FALSE},
    {D3DRS_DITHERENABLE, FALSE},
}};

constexpr std::array<std::pair<D3DSAMPLERSTATETYPE, DWORD>, 6> sampler_states{{
    {D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP},
    {D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP},
    {D3DSAMP_MAGFILTER, D3DTEXF_LINEAR},
    {D3DSAMP_MINFILTER, D3DTEXF_LINEAR},
    {D3DSAMP_MIPFILTER, D3DTEXF_NONE},
    {D3DSAMP_SRGBTEXTURE, FALSE},
}};

void check(HRESULT result, const char* resource)
{
    if (FAILED(result)) {
        throw std::runtime_error(
            std::format("Direct3D 9 refused its {}, error {:08X}", resource, static_cast<std::uint32_t>(result)));
    }
}

std::vector<DWORD> words_of(std::span<const BYTE> code)
{
    std::vector<DWORD> words(code.size() / sizeof(DWORD));
    std::memcpy(words.data(), code.data(), code.size());
    return words;
}

RECT scissor_of(const Quad& quad, const TargetSize& size)
{
    const auto width = static_cast<LONG>(size.width);
    const auto height = static_cast<LONG>(size.height);
    if (!quad.clip) {
        return {.left = 0, .top = 0, .right = width, .bottom = height};
    }
    const float across = static_cast<float>(size.width) / screen_width;
    const float down = static_cast<float>(size.height) / screen_height;
    const auto pixel = [](float position, LONG limit) { return std::clamp(std::lround(position), 0L, limit); };
    return {.left = pixel(quad.clip->left * across, width),
        .top = pixel(quad.clip->top * down, height),
        .right = pixel(quad.clip->right * across, width),
        .bottom = pixel(quad.clip->bottom * down, height)};
}

D3DFORMAT device_format(PixelFormat format)
{
    switch (format) {
    case PixelFormat::bc1:
        return D3DFMT_DXT1;
    case PixelFormat::bc3:
        return D3DFMT_DXT5;
    default:
        return D3DFMT_A8R8G8B8;
    }
}

void fill_texture(IDirect3DTexture9* texture, const TextureSheet& sheet)
{
    const RowLayout layout = rows_of(sheet.format, sheet.width, sheet.height);
    D3DLOCKED_RECT locked{};
    check(texture->LockRect(0, &locked, nullptr, 0), "sheet memory");
    const std::span<const std::uint8_t> pixels(sheet.pixels);
    const std::span<std::uint8_t> written(
        static_cast<std::uint8_t*>(locked.pBits), layout.rows * static_cast<std::size_t>(locked.Pitch));
    for (std::size_t row = 0; row < layout.rows; ++row) {
        std::ranges::copy(pixels.subspan(row * layout.bytes, layout.bytes),
            written.subspan(row * static_cast<std::size_t>(locked.Pitch)).begin());
    }
    texture->UnlockRect(0);
}

TargetSize size_of(IDirect3DSurface9* target)
{
    D3DSURFACE_DESC description{};
    check(target->GetDesc(&description), "target size");
    return {.width = description.Width, .height = description.Height};
}

}

QuadRenderer::QuadRenderer(ComPtr<IDirect3DDevice9> device) : m_device(std::move(device))
{
    create_shaders();
    check(m_device->CreateStateBlock(D3DSBT_ALL, &m_game_state), "state block");
    constexpr std::uint8_t full = 0xFF;
    m_white.texture = create_texture({.width = 1, .height = 1, .pixels = std::vector<std::uint8_t>(bgra_bytes, full)});
}

void QuadRenderer::create_shaders()
{
    const std::array<std::pair<std::span<const BYTE>, ComPtr<IDirect3DPixelShader9>*>, 9> pixel_shaders{{
        {quad_pixel_shader, &m_pixel_shader},
        {quad_blue_shader, &m_blue_shader},
        {quad_magenta_shader, &m_magenta_shader},
        {quad_pink_shader, &m_pink_shader},
        {quad_gold_shader, &m_gold_shader},
        {quad_lettering_shader, &m_lettering_shader},
        {quad_whitened_shader, &m_whitened_shader},
        {quad_greyed_shader, &m_greyed_shader},
        {quad_inked_shader, &m_inked_shader},
    }};
    for (const auto& [code, shader] : pixel_shaders) {
        check(m_device->CreatePixelShader(words_of(code).data(), shader->GetAddressOf()), "pixel shader");
    }
    check(m_device->CreateVertexShader(words_of(quad_vertex_shader).data(), &m_vertex_shader), "vertex shader");
    constexpr WORD uv_offset = offsetof(ShapePoint, u);
    constexpr WORD color_offset = sizeof(ShapePoint);
    const std::array<D3DVERTEXELEMENT9, 4> elements{{
        {0, 0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
        {0, uv_offset, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
        {0, color_offset, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
        D3DDECL_END(),
    }};
    check(m_device->CreateVertexDeclaration(elements.data(), &m_layout), "vertex layout");
}

ComPtr<IDirect3DTexture9> QuadRenderer::create_texture(const TextureSheet& sheet)
{
    const D3DFORMAT format = device_format(sheet.format);
    const auto width = static_cast<UINT>(sheet.width);
    const auto height = static_cast<UINT>(sheet.height);
    ComPtr<IDirect3DTexture9> source;
    ComPtr<IDirect3DTexture9> texture;
    check(m_device->CreateTexture(width, height, 1, 0, format, D3DPOOL_SYSTEMMEM, &source, nullptr), "sheet source");
    fill_texture(source.Get(), sheet);
    check(m_device->CreateTexture(width, height, 1, 0, format, D3DPOOL_DEFAULT, &texture, nullptr), "sheet");
    check(m_device->UpdateTexture(source.Get(), texture.Get()), "sheet copy");
    return texture;
}

QuadRenderer::Sheet QuadRenderer::create_sheet(const TextureSheet& sheet)
{
    return {.texture = create_texture(sheet),
        .tint = sheet.tint,
        .size = {static_cast<float>(sheet.width), static_cast<float>(sheet.height), 0.0F, 0.0F}};
}

void QuadRenderer::add_sheet(const TextureSheet& sheet)
{
    m_sheets.push_back(create_sheet(sheet));
}

void QuadRenderer::change_sheet(std::size_t place, const TextureSheet& sheet)
{
    m_sheets.at(place) = create_sheet(sheet);
}

void QuadRenderer::write_vertices(const DrawList& list)
{
    const std::size_t count = list.size() * corner_order.size();
    if (count > m_capacity) {
        m_capacity = count * 2;
        m_vertices.Reset();
        check(m_device->CreateVertexBuffer(static_cast<UINT>(m_capacity * sizeof(Vertex)),
                  D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &m_vertices, nullptr),
            "vertex buffer");
    }
    void* memory = nullptr;
    check(m_vertices->Lock(0, static_cast<UINT>(count * sizeof(Vertex)), &memory, D3DLOCK_DISCARD), "vertex memory");
    const std::span<Vertex> vertices(static_cast<Vertex*>(memory), count);
    std::size_t next = 0;
    for (const Quad& quad : list) {
        for (const std::size_t corner : corner_order) {
            vertices[next++] = {.point = quad.corners[corner], .color = quad.color};
        }
    }
    m_vertices->Unlock();
}

void QuadRenderer::bind(const TargetSize& size)
{
    for (const auto& [state, value] : render_states) {
        m_device->SetRenderState(state, value);
    }
    for (const auto& [state, value] : sampler_states) {
        m_device->SetSamplerState(0, state, value);
    }
    const std::array<float, 4> pixels_to_clip{clip_range / screen_width, -clip_range / screen_height,
        -1.0F - 1.0F / static_cast<float>(size.width), 1.0F + 1.0F / static_cast<float>(size.height)};
    m_device->SetVertexDeclaration(m_layout.Get());
    m_device->SetStreamSource(0, m_vertices.Get(), 0, sizeof(Vertex));
    m_device->SetStreamSourceFreq(0, 1);
    m_device->SetVertexShader(m_vertex_shader.Get());
    m_device->SetVertexShaderConstantF(0, pixels_to_clip.data(), 1);
}

IDirect3DPixelShader9* QuadRenderer::shader_for(const Quad& quad, const Sheet& sheet) const
{
    switch (quad.paint) {
    case Paint::lettering:
        return m_lettering_shader.Get();
    case Paint::glowing:
        return m_whitened_shader.Get();
    case Paint::greyed:
        return m_greyed_shader.Get();
    case Paint::inked:
        return m_inked_shader.Get();
    case Paint::plain:
    case Paint::added:
        break;
    }
    switch (sheet.tint) {
    case SheetTint::blue:
        return m_blue_shader.Get();
    case SheetTint::magenta:
        return m_magenta_shader.Get();
    case SheetTint::pink:
        return m_pink_shader.Get();
    case SheetTint::gold:
        return m_gold_shader.Get();
    case SheetTint::white:
        return m_whitened_shader.Get();
    case SheetTint::none:
        break;
    }
    return m_pixel_shader.Get();
}

void QuadRenderer::bind_quad(const Quad& quad, const TargetSize& size)
{
    const RECT scissor = scissor_of(quad, size);
    const Sheet& sheet = quad.sheet ? m_sheets.at(*quad.sheet) : m_white;
    m_device->SetScissorRect(&scissor);
    const bool added = quad.paint == Paint::added || quad.paint == Paint::glowing;
    m_device->SetRenderState(D3DRS_DESTBLEND, added ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
    m_device->SetPixelShader(shader_for(quad, sheet));
    m_device->SetPixelShaderConstantF(0, sheet.size.data(), 1);
    m_device->SetTexture(0, sheet.texture.Get());
}

void QuadRenderer::draw_quads(const DrawList& list, const TargetSize& size)
{
    const auto same_state = [](const Quad& first, const Quad& second) {
        return first.sheet == second.sheet && first.paint == second.paint && first.clip == second.clip;
    };
    std::size_t first = 0;
    while (first < list.size()) {
        std::size_t last = first + 1;
        while (last < list.size() && same_state(list[first], list[last])) {
            ++last;
        }
        bind_quad(list[first], size);
        m_device->DrawPrimitive(D3DPT_TRIANGLELIST, static_cast<UINT>(first * corner_order.size()),
            static_cast<UINT>((last - first) * corner_order.size() / corners_per_triangle));
        first = last;
    }
}

void QuadRenderer::draw(const DrawList& list, IDirect3DSurface9* target)
{
    const TargetSize size = size_of(target);
    if (!list.empty()) {
        write_vertices(list);
    }
    ComPtr<IDirect3DSurface9> game_target;
    ComPtr<IDirect3DSurface9> game_depth;
    m_device->GetRenderTarget(0, &game_target);
    m_device->GetDepthStencilSurface(&game_depth);
    m_game_state->Capture();
    m_device->SetRenderTarget(0, target);
    m_device->SetDepthStencilSurface(nullptr);
    m_device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    m_device->Clear(0, nullptr, D3DCLEAR_TARGET, black, 0.0F, 0);
    if (!list.empty()) {
        bind(size);
        draw_quads(list, size);
    }
    m_device->SetRenderTarget(0, game_target.Get());
    m_device->SetDepthStencilSurface(game_depth.Get());
    m_game_state->Apply();
}

}
