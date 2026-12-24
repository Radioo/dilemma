#pragma once

#include "sub_screen/movie_clip.h"
#include "sub_screen/texture_sheet.h"

#include <windows.h>

#include <d3d9.h>
#include <wrl/client.h>

#include <cstddef>
#include <vector>

namespace dilemma::sub_screen {

inline constexpr float screen_width = 1920.0F;
inline constexpr float screen_height = 1080.0F;

struct TargetSize {
    unsigned width = 0;
    unsigned height = 0;
};

class QuadRenderer {
public:
    explicit QuadRenderer(Microsoft::WRL::ComPtr<IDirect3DDevice9> device);

    void add_sheet(const TextureSheet& sheet);
    void draw(const DrawList& list, IDirect3DSurface9* target);

private:
    struct Sheet {
        Microsoft::WRL::ComPtr<IDirect3DTexture9> texture;
        SheetTint tint = SheetTint::none;
    };

    struct Vertex {
        ShapePoint point;
        afp_math::Channels color{};
    };

    void create_shaders();
    [[nodiscard]] Microsoft::WRL::ComPtr<IDirect3DTexture9> create_texture(const TextureSheet& sheet);
    [[nodiscard]] IDirect3DPixelShader9* shader_for(const Quad& quad, const Sheet& sheet) const;
    void write_vertices(const DrawList& list);
    void bind(const TargetSize& size);
    void bind_quad(const Quad& quad, const TargetSize& size);
    void draw_quads(const DrawList& list, const TargetSize& size);

    Microsoft::WRL::ComPtr<IDirect3DDevice9> m_device;
    Microsoft::WRL::ComPtr<IDirect3DStateBlock9> m_game_state;
    Microsoft::WRL::ComPtr<IDirect3DVertexDeclaration9> m_layout;
    Microsoft::WRL::ComPtr<IDirect3DVertexShader9> m_vertex_shader;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> m_pixel_shader;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> m_blue_shader;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> m_magenta_shader;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> m_lettering_shader;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> m_whitened_shader;
    Microsoft::WRL::ComPtr<IDirect3DVertexBuffer9> m_vertices;
    Sheet m_white;
    std::vector<Sheet> m_sheets;
    std::size_t m_capacity = 0;
};

}
