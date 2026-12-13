#include "games/booth/afp_objects.h"

#include "hook/game_module.h"

#include "core/memory.h"
#include "games/booth/afp_layout.h"

#include <algorithm>
#include <array>
#include <span>

namespace dilemma::booth::afp_objects {

namespace {

using ClipIdOf = int(__cdecl*)(std::uintptr_t object);

constexpr std::uint32_t object_hidden = 0x20000;

namespace clip_id {
constexpr std::uint32_t kind_shift = 27;
constexpr std::uint32_t kind_mask = 0xF;
constexpr std::uint32_t clip_kind = 3;
}

struct ClipEntry {
    std::uint32_t id;
    std::uintptr_t object;
};

std::uintptr_t g_libafp = 0;
ClipIdOf g_id_of = nullptr;

}

bool install(HMODULE libafp)
{
    g_libafp = game::module_base(libafp);
    if (!afp_layout::code::clip_lookup.matches(g_libafp) || !afp_layout::code::clip_id_of.matches(g_libafp)) {
        return false;
    }
    g_id_of = function_at<ClipIdOf>(afp_layout::code::clip_id_of.address(g_libafp));
    return true;
}

std::uintptr_t object_of(int clip)
{
    const auto id = static_cast<std::uint32_t>(clip);
    if (((id >> clip_id::kind_shift) & clip_id::kind_mask) != clip_id::clip_kind) {
        return 0;
    }
    const std::uint32_t index = id & 0xFFFF;
    if (index >= afp_layout::module::clip_count.get(g_libafp)) {
        return 0;
    }
    const auto entry = read<ClipEntry>(afp_layout::module::clip_table.get(g_libafp) + index * sizeof(ClipEntry));
    return entry.id == id ? entry.object : 0;
}

bool valid(int clip)
{
    return object_of(clip) != 0;
}

std::optional<int> parent(int clip)
{
    const std::uintptr_t object = object_of(clip);
    if (object == 0) {
        return std::nullopt;
    }
    const std::uintptr_t parent = afp_layout::object::parent.get(object);
    if (parent == 0) {
        return std::nullopt;
    }
    return clip_of(parent);
}

int clip_of(std::uintptr_t object)
{
    return g_id_of(object);
}

afp_math::Matrix local_matrix(std::uintptr_t object)
{
    const auto anchor = afp_layout::object::anchor.get(object);
    return afp_math::multiply(afp_layout::object::matrix.get(object), afp_math::translation(-anchor[0], -anchor[1]));
}

afp_math::Color color_of(std::uintptr_t object)
{
    const std::uintptr_t transform = afp_layout::object::color.get(object);
    if (transform == 0) {
        return afp_math::no_tint;
    }
    const auto values = read<std::array<float, 2 * afp_math::color_channels>>(transform);
    afp_math::Color color{};
    std::ranges::copy(std::span(values).first<afp_math::color_channels>(), color.multiply.begin());
    std::ranges::copy(std::span(values).last<afp_math::color_channels>(), color.add.begin());
    return color;
}

bool is_shown(std::uintptr_t object)
{
    return (afp_layout::object::flags.get(object) & object_hidden) == 0;
}

}
