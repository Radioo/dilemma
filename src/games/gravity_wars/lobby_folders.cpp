#include "games/gravity_wars/lobby_folders.h"

#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/music_select_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace dilemma::gravity_wars::lobby_folders {

namespace {

namespace layout = music_select_layout;
using layout::CMusicSelectScene::folders;

constexpr PerEdition<std::uintptr_t> folder_kind_rva{.gravity_wars = 0x159530, .heavenly_haven = 0x17EBC0};
constexpr std::int32_t all_songs_folder = 0;

struct FolderSwitch {
    std::int32_t steps = 0;
    WantedSong wanted;
    bool stepped = false;
};

safetyhook::MidHook g_folder_menu_hook;
std::optional<FolderSwitch> g_folder_switch;

std::optional<std::ptrdiff_t> position_of_all_songs(std::span<const std::int32_t> ids)
{
    const auto all_songs = std::ranges::find(ids, all_songs_folder);
    return all_songs == ids.end() ? std::nullopt : std::optional{all_songs - ids.begin()};
}

void want_song(FolderSwitch& folder_switch, std::uintptr_t scene)
{
    const std::uintptr_t list = layout::list_of(scene);
    layout::music_list::wanted_song.set(list, folder_switch.wanted.song);
    layout::music_list::wanted_difficulty.set(list, folder_switch.wanted.difficulty);
    folder_switch.stepped = true;
}

std::uintptr_t kind_of(std::uintptr_t folder)
{
    return register_calls::eax_of_eax_ecx_call(game::address(*folder_kind_rva), 0, folder);
}

namespace in_gravity_wars {

constexpr CodeSite menu_start_test{0x13DD90, {0x84, 0xC0, 0x0F, 0x85, 0x82}};
constexpr std::uintptr_t menu_rebuild_rva = 0x13DDD5;
constexpr std::uintptr_t menu_close_rva = 0x13DE1A;
constexpr std::uintptr_t current_folder_rva = 0xA30A0;
constexpr std::uintptr_t sort_label_rva = 0x13B520;

constexpr Field<std::uintptr_t> scene_sort_select{0xE8};
constexpr Field<std::uintptr_t> scene_sort_label_clip{0xF0};

namespace folder_list {
constexpr Field<std::int32_t> current{0x74};
constexpr Field<std::array<std::int32_t, 32>> ids{0x78};
constexpr Field<std::int32_t> count{0xF8};
}

namespace sort_select {
constexpr Field<std::int32_t> order{0x4C};
constexpr Field<std::int32_t> highlighted{0x50};
}

namespace CMovieClip {
constexpr Field<std::uintptr_t> vtable{0x00};
constexpr Field<std::uintptr_t> set_label{0x20};
}

constexpr std::uintptr_t blaster_kind = 4;
constexpr std::int32_t sort_by_title = 0;
constexpr std::int32_t sort_by_hit_chart = 3;
constexpr int no_frame = -1;

using SortLabelFn = const char*(__fastcall*)(std::int32_t order);
using SetLabelFn = int(__thiscall*)(std::uintptr_t clip, const char* label, int frame);

bool lists_songs(std::uintptr_t scene)
{
    const auto folder = static_cast<std::uintptr_t>(
        register_calls::eax_of_esi_call(game::address(current_folder_rva), folders.get(scene)));
    return kind_of(folder) != blaster_kind;
}

bool sorted_by_hit_chart(std::uintptr_t scene)
{
    return sort_select::order.get(scene_sort_select.get(scene)) == sort_by_hit_chart;
}

std::optional<std::int32_t> steps_to_all_songs(std::uintptr_t scene)
{
    const std::uintptr_t offered = folders.get(scene);
    const auto ids = folder_list::ids.get(offered);
    const auto count = static_cast<std::size_t>(std::max(folder_list::count.get(offered), 0));
    const auto position = position_of_all_songs(std::span{ids}.first(std::min(count, ids.size())));
    if (!position) {
        return std::nullopt;
    }
    const std::int32_t steps = static_cast<std::int32_t>(*position) - folder_list::current.get(offered);
    return steps == 0 && !sorted_by_hit_chart(scene) ? std::nullopt : std::optional{steps};
}

void sort_by_title_if_songs_are_hidden(std::uintptr_t scene)
{
    if (!sorted_by_hit_chart(scene)) {
        return;
    }
    const std::uintptr_t sorts = scene_sort_select.get(scene);
    sort_select::order.set(sorts, sort_by_title);
    sort_select::highlighted.set(sorts, sort_by_title);
    const char* label = function_at<SortLabelFn>(game::address(sort_label_rva))(sort_by_title);
    const std::uintptr_t clip = scene_sort_label_clip.get(scene);
    const std::uintptr_t set_label = CMovieClip::set_label.get(CMovieClip::vtable.get(clip));
    function_at<SetLabelFn>(set_label)(clip, label, no_frame);
}

void on_menu_start_test(safetyhook::Context& ctx)
{
    if (!g_folder_switch) {
        return;
    }
    if (g_folder_switch->stepped) {
        ctx.eip = game::address(menu_close_rva);
        g_folder_switch.reset();
        return;
    }
    want_song(*g_folder_switch, ctx.ebp);
    sort_by_title_if_songs_are_hidden(ctx.ebp);
    if (g_folder_switch->steps == 0) {
        ctx.eip = game::address(menu_rebuild_rva);
        return;
    }
    ctx.eax = 0;
    ctx.esi = static_cast<std::uintptr_t>(g_folder_switch->steps);
}

}

namespace in_heavenly_haven {

constexpr CodeSite menu_knobs_read{0x15D613, {0x89, 0x44, 0x24, 0x14, 0x32}};
constexpr std::uintptr_t menu_close_rva = 0x15D76C;
constexpr std::uintptr_t current_folder_rva = 0xADE20;

namespace folder_menu {
constexpr std::size_t difficulties = 5;
constexpr Field<std::array<std::uintptr_t, difficulties>> groups{0xBC};
constexpr Field<std::array<std::int32_t, difficulties>> group_counts{0xD0};
constexpr Field<std::int32_t> current_group{0xE4};
constexpr Field<std::uint32_t> difficulty{0xF0};
}

namespace folder_group {
constexpr std::uintptr_t size = 0x34;
constexpr Field<const std::int32_t*> ids{0x24};
constexpr Field<std::int32_t> count{0x2C};
constexpr Field<std::int32_t> current{0x30};
}

constexpr std::uintptr_t floor_kind = 15;
constexpr std::uintptr_t matching_event_kind = 16;

bool lists_songs(std::uintptr_t scene)
{
    const auto folder = static_cast<std::uintptr_t>(
        register_calls::eax_of_eax_call(game::address(current_folder_rva), folders.get(scene)));
    const std::uintptr_t kind = kind_of(folder);
    return kind != floor_kind && kind != matching_event_kind;
}

std::optional<std::int32_t> steps_to_all_songs(std::uintptr_t scene)
{
    const std::uintptr_t menu = folders.get(scene);
    const std::uint32_t difficulty = folder_menu::difficulty.get(menu);
    if (difficulty >= folder_menu::difficulties) {
        return std::nullopt;
    }
    const std::uintptr_t groups = folder_menu::groups.get(menu)[difficulty];
    const std::int32_t current = folder_menu::current_group.get(menu);
    for (std::int32_t i = 0; i < folder_menu::group_counts.get(menu)[difficulty]; ++i) {
        const std::uintptr_t group = groups + static_cast<std::uintptr_t>(i) * folder_group::size;
        const auto count = static_cast<std::size_t>(std::max(folder_group::count.get(group), 0));
        const auto position = position_of_all_songs({folder_group::ids.get(group), count});
        if (position && i != current) {
            folder_group::current.set(group, static_cast<std::int32_t>(*position));
            return i - current;
        }
    }
    return std::nullopt;
}

void on_menu_knobs_read(safetyhook::Context& ctx)
{
    if (!g_folder_switch) {
        return;
    }
    if (g_folder_switch->stepped) {
        ctx.eip = game::address(menu_close_rva);
        g_folder_switch.reset();
        return;
    }
    want_song(*g_folder_switch, ctx.edi);
    ctx.esi = 0;
    ctx.eax = static_cast<std::uintptr_t>(g_folder_switch->steps);
}

}

}

bool lists_songs(std::uintptr_t scene)
{
    return running_edition() == Edition::heavenly_haven ? in_heavenly_haven::lists_songs(scene)
                                                        : in_gravity_wars::lists_songs(scene);
}

bool open_all_songs(std::uintptr_t scene, const WantedSong& wanted)
{
    const std::optional<std::int32_t> steps = running_edition() == Edition::heavenly_haven
        ? in_heavenly_haven::steps_to_all_songs(scene)
        : in_gravity_wars::steps_to_all_songs(scene);
    if (!steps) {
        return false;
    }
    g_folder_switch = FolderSwitch{.steps = *steps, .wanted = wanted};
    return true;
}

void forget()
{
    g_folder_switch.reset();
}

bool install()
{
    g_folder_menu_hook = running_edition() == Edition::heavenly_haven
        ? game::mid_hook_at(in_heavenly_haven::menu_knobs_read, in_heavenly_haven::on_menu_knobs_read)
        : game::mid_hook_at(in_gravity_wars::menu_start_test, in_gravity_wars::on_menu_start_test);
    return static_cast<bool>(g_folder_menu_hook);
}

}
