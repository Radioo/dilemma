#include "games/vivid_wave/saved_settings.h"

#include "features/profile_settings.h"
#include "games/vivid_wave/scene_ids.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <cstdint>

namespace dilemma::vivid_wave::saved_settings {

namespace {

constexpr CodeSite game_save_sender{0x6299D0, {0x40, 0x53, 0x56, 0x48, 0x83}};
constexpr CodeSite game_load_receiver{0x626340, {0x40, 0x53, 0x48, 0x83, 0xEC}};
constexpr CodeSite scene_attached{0x634C3C, {0xE8, 0x0F, 0x32, 0xEB, 0xFF}};
constexpr game::Global<std::uintptr_t> property_node_create{0x67BB50};
constexpr game::Global<std::uintptr_t> property_search{0x67BD48};
constexpr game::Global<std::uintptr_t> property_node_refer{0x67BD40};

safetyhook::InlineHook g_save_hook;
safetyhook::InlineHook g_load_hook;
safetyhook::MidHook g_scene_hook;

char hooked_game_save_sender(std::uintptr_t call, std::uintptr_t request)
{
    const char built = g_save_hook.call<char>(call, request);
    if (built != 0) {
        profile_settings::append(property_node_create.get(), request);
    }
    return built;
}

char hooked_game_load_receiver(std::uintptr_t call, std::uintptr_t response)
{
    const char parsed = g_load_hook.call<char>(call, response);
    profile_settings::read(property_search.get(), property_node_refer.get(), response);
    return parsed;
}

void on_scene_attached(safetyhook::Context& ctx)
{
    const auto scene = static_cast<std::int32_t>(ctx.rcx);
    if (scene == scene_id::music_select || std::ranges::contains(scene_id::song_scenes, scene)) {
        profile_settings::start_credit();
    } else if (std::ranges::contains(scene_id::title_scenes, scene)
        || std::ranges::contains(scene_id::credit_over_scenes, scene)) {
        profile_settings::end_credit();
    }
}

}

bool install()
{
    if (!game::matches(game_save_sender) || !game::matches(game_load_receiver) || !game::matches(scene_attached)) {
        return false;
    }
    g_save_hook = game::inline_hook_at(game_save_sender, &hooked_game_save_sender);
    g_load_hook = game::inline_hook_at(game_load_receiver, &hooked_game_load_receiver);
    g_scene_hook = game::mid_hook_at(scene_attached, on_scene_attached);
    return g_save_hook && g_load_hook && g_scene_hook;
}

}
