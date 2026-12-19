#include "games/infinite_infection/afp_objects.h"

#include "hook/game_module.h"

#include "features/afp_layer_layout.h"

#include <cstdint>

namespace dilemma::infinite_infection::afp_objects {

namespace {

using ClipLookup = std::uintptr_t(__cdecl*)(std::uint32_t id);
using TagCharacterId = std::uint32_t(__cdecl*)(std::uintptr_t tag);
using ObjectStep = int(__cdecl*)(std::uintptr_t object);
using LayerSwitch = int(__cdecl*)(std::uint32_t layer);

namespace clip_id {
constexpr std::uint32_t kind_shift = 27;
constexpr std::uint32_t kind_mask = 0xF;
constexpr std::uint32_t clip_kind = 4;
}

constexpr std::uint32_t no_character = 0xFFFF;

ClipLookup g_lookup = nullptr;
TagCharacterId g_tag_character_id = nullptr;
ObjectStep g_set_play_work_character = nullptr;
ObjectStep g_update_draw_flags = nullptr;
LayerSwitch g_enter_layer = nullptr;
LayerSwitch g_restore_layer = nullptr;
std::uintptr_t g_libafp = 0;

class LayerScope {
public:
    explicit LayerScope(std::uintptr_t object)
        : m_stream(afp_layer_layout::module::current_stream.get(g_libafp)),
          m_layer(afp_layer_layout::module::current_layer.get(g_libafp))
    {
        g_enter_layer(afp_layer_layout::object::layer_id.get(object));
    }
    LayerScope(const LayerScope&) = delete;
    LayerScope& operator=(const LayerScope&) = delete;
    LayerScope(LayerScope&&) = delete;
    LayerScope& operator=(LayerScope&&) = delete;
    ~LayerScope()
    {
        afp_layer_layout::module::export_flag.set(g_libafp, 0);
        afp_layer_layout::module::current_stream.set(g_libafp, m_stream);
        g_restore_layer(m_layer);
    }

private:
    std::uint32_t m_stream;
    std::uint32_t m_layer;
};

std::uintptr_t object_of(int clip)
{
    const auto id = static_cast<std::uint32_t>(clip);
    if (((id >> clip_id::kind_shift) & clip_id::kind_mask) != clip_id::clip_kind) {
        return 0;
    }
    return g_lookup(id);
}

int clip_of(std::uintptr_t object)
{
    return static_cast<int>(afp_layer_layout::object::id.get(object));
}

template <typename Fn> Fn code_at(std::uintptr_t base, const CodeSite& site)
{
    return function_at<Fn>(site.address(base));
}

}

bool install(HMODULE libafp)
{
    const std::uintptr_t base = game::module_base(libafp);
    if (!afp_layer_layout::code::clip_lookup.matches(base) || !afp_layer_layout::code::tag_character_id.matches(base)
        || !afp_layer_layout::code::set_play_work_character.matches(base)
        || !afp_layer_layout::code::update_draw_flags.matches(base)
        || !afp_layer_layout::code::enter_layer.matches(base) || !afp_layer_layout::code::restore_layer.matches(base)) {
        return false;
    }
    g_libafp = base;
    g_enter_layer = code_at<LayerSwitch>(base, afp_layer_layout::code::enter_layer);
    g_restore_layer = code_at<LayerSwitch>(base, afp_layer_layout::code::restore_layer);
    g_lookup = code_at<ClipLookup>(base, afp_layer_layout::code::clip_lookup);
    g_tag_character_id = code_at<TagCharacterId>(base, afp_layer_layout::code::tag_character_id);
    g_set_play_work_character = code_at<ObjectStep>(base, afp_layer_layout::code::set_play_work_character);
    g_update_draw_flags = code_at<ObjectStep>(base, afp_layer_layout::code::update_draw_flags);
    return true;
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
    const std::uintptr_t parent = afp_layer_layout::object::parent.get(object);
    if (parent == 0) {
        return std::nullopt;
    }
    return clip_of(parent);
}

std::vector<int> timeline_children(int clip)
{
    std::vector<int> children;
    const std::uintptr_t object = object_of(clip);
    if (object == 0) {
        return children;
    }
    for (std::uintptr_t child = afp_layer_layout::object::first_child.get(object); child != 0;
        child = afp_layer_layout::object::next.get(child)) {
        if ((afp_layer_layout::object::flags.get(child)
                & (afp_layer_layout::object::dead | afp_layer_layout::object::script_created))
            == 0) {
            children.push_back(clip_of(child));
        }
    }
    return children;
}

std::optional<int> character_of(int clip)
{
    const std::uintptr_t object = object_of(clip);
    if (object == 0) {
        return std::nullopt;
    }
    const std::uintptr_t tag = afp_layer_layout::object::character.get(object);
    if (tag == 0) {
        return std::nullopt;
    }
    const std::uint32_t character = g_tag_character_id(tag);
    if (character == no_character) {
        return std::nullopt;
    }
    return static_cast<int>(character);
}

bool show_character_of(int clip, int source)
{
    const std::uintptr_t object = object_of(clip);
    const std::uintptr_t source_object = object_of(source);
    if (object == 0 || source_object == 0 || afp_layer_layout::object::first_child.get(object) != 0) {
        return false;
    }
    const LayerScope scope(object);
    afp_layer_layout::object::character.set(object, afp_layer_layout::object::character.get(source_object));
    g_set_play_work_character(object);
    g_update_draw_flags(object);
    return true;
}

}
