#include "features/afp_clips.h"

#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::afp_clips {

namespace {

using LayerFind = int(__cdecl*)(int layer, const char* path);
using ClipCreate = int(__cdecl*)(int parent, const char* path, int depth);
using ClipLoadBitmap = int(__cdecl*)(int clip, const char* bitmap);
using ClipSetParam = int(__cdecl*)(int clip, int mode, std::uintptr_t value);
using ClipGetParam = int(__cdecl*)(int clip, int mode, void* value);

namespace param {
constexpr int position = 0x1000;
constexpr int scale = 0x1003;
constexpr int color_multiply = 0x1004;
constexpr int color_add = 0x1005;
constexpr int blend = 0x1006;
constexpr int visible = 0x1007;
constexpr int matrix = 0x100E;
constexpr int anchor = 0x101B;
constexpr int local_mask = 0x1024;
}

constexpr std::uintptr_t additive_blend = 8;

Objects g_objects{};
LayerFind g_find = nullptr;
ClipCreate g_create = nullptr;
ClipLoadBitmap g_load_bitmap = nullptr;
ClipSetParam g_set_param = nullptr;
ClipGetParam g_get_param = nullptr;

}

bool install(HMODULE libafp, const Objects& objects)
{
    g_objects = objects;
    g_find = game::export_of<LayerFind>(libafp, "afp_layer_mc_refer");
    g_create = game::export_of<ClipCreate>(libafp, "afp_mc_create");
    g_load_bitmap = game::export_of<ClipLoadBitmap>(libafp, "afp_mc_load_bitmap");
    g_set_param = game::export_of<ClipSetParam>(libafp, "afp_mc_set_param");
    g_get_param = game::export_of<ClipGetParam>(libafp, "afp_mc_get_param");
    return g_find != nullptr && g_create != nullptr && g_load_bitmap != nullptr && g_set_param != nullptr
        && g_get_param != nullptr;
}

int find(int layer, const char* name)
{
    return g_find(layer, name);
}

bool valid(int clip)
{
    return g_objects.valid(clip);
}

std::optional<int> parent(int clip)
{
    return g_objects.parent(clip);
}

int root(int clip)
{
    int top = clip;
    for (std::optional<int> above = parent(top); above; above = parent(top)) {
        top = *above;
    }
    return top;
}

int create(int parent, const char* name, int depth)
{
    return g_create(parent, name, depth);
}

void show_bitmap(int clip, const char* bitmap)
{
    g_load_bitmap(clip, bitmap);
}

void set_position(int clip, float x, float y)
{
    const std::array<float, 2> position{x, y};
    g_set_param(clip, param::position, address_of(position.data()));
}

void set_scale(int clip, float scale)
{
    const std::array<float, 2> factors{scale, scale};
    g_set_param(clip, param::scale, address_of(factors.data()));
}

void set_color(int clip, const Color& color)
{
    g_set_param(clip, param::color_multiply, address_of(color.multiply.data()));
    g_set_param(clip, param::color_add, address_of(color.add.data()));
}

void set_visible(int clip, bool visible)
{
    g_set_param(clip, param::visible, visible ? 1 : 0);
}

void set_additive(int clip)
{
    g_set_param(clip, param::blend, additive_blend);
}

void set_mask(int clip, const CutRect& rect)
{
    const std::array<int, 4> bounds{rect.x, rect.y, rect.width, rect.height};
    g_set_param(clip, param::local_mask, address_of(bounds.data()));
}

void set_matrix(int clip, const afp_math::Matrix& matrix)
{
    g_set_param(clip, param::matrix, address_of(matrix.data()));
}

afp_math::Matrix matrix_of(int clip)
{
    afp_math::Matrix matrix = afp_math::identity;
    g_get_param(clip, param::matrix, matrix.data());
    return matrix;
}

std::array<float, 2> anchor_of(int clip)
{
    std::array<float, 2> anchor{};
    g_get_param(clip, param::anchor, anchor.data());
    return anchor;
}

Color color_of(int clip)
{
    Color color = afp_math::no_tint;
    g_get_param(clip, param::color_multiply, color.multiply.data());
    g_get_param(clip, param::color_add, color.add.data());
    return color;
}

bool is_shown(int clip)
{
    bool shown = false;
    g_get_param(clip, param::visible, &shown);
    return shown;
}

}
