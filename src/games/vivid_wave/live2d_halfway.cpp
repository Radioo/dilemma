#include "games/vivid_wave/live2d_halfway.h"

#include "core/memory.h"
#include "core/saved_ranges.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dilemma::vivid_wave::live2d_halfway {

namespace {

constexpr CodeSite update_model{0x2B2110, {0x48, 0x8B, 0xC4, 0x53, 0x56}};
constexpr CodeSite step_loaded{0x2B2135, {0x48, 0x89, 0x68, 0x10, 0xF3}};
constexpr CodeSite motion_updated{0x2C3411, {0x80, 0x7F, 0x19, 0x00, 0xF3}};
constexpr CodeSite thread_data{0x3BB964, {0x48, 0x89, 0x5C, 0x24, 0x08}};
constexpr float half_a_frame = 1.0F / 120.0F;

struct Block {
    Field<std::uintptr_t> pointer;
    std::size_t size;
};

namespace character {
constexpr std::size_t size = 0x268;
constexpr Field<std::uintptr_t> model{0x10};
constexpr Field<std::uintptr_t> physics{0x50};
constexpr Field<std::uint8_t> starts_idle_motions{0x1D0};
constexpr std::array motion_managers{Field<std::uintptr_t>{0x18}, Field<std::uintptr_t>{0x20}};
constexpr Block eye_blink{.pointer{0x28}, .size = 0x48};
constexpr Block breath{.pointer{0x30}, .size = 0x28};
constexpr Block target_point{.pointer{0x48}, .size = 0x28};
}

namespace manager {
constexpr std::size_t size = 0x40;
constexpr Records motions{.first{0x18}, .count{0x20}, .stride = sizeof(std::uintptr_t)};
}

namespace motion {
constexpr std::size_t size = 0x40;
constexpr Field<std::uint8_t> finished{0x19};
}

namespace rig {
constexpr Field<std::uintptr_t> of_physics{0x8};
constexpr Records outputs{.first{0x40}, .count{0x48}, .stride = 0x48};
constexpr Records particles{.first{0x58}, .count{0x60}, .stride = 0x40};
}

namespace model {
constexpr std::size_t value_size = sizeof(float);
constexpr Records parts_not_in_model{.first{0x10}, .count{0x20}, .stride = 0x10};
constexpr Records parameters_not_in_model{.first{0x50}, .count{0x60}, .stride = 0x10};
constexpr Records saved_parameters{.first{0x90}, .count{0x98}, .stride = value_size};
constexpr Field<std::uintptr_t> core{0xA0};
constexpr Field<std::uintptr_t> parameters{0xA8};
constexpr Field<std::uintptr_t> part_opacities{0xC0};
constexpr Field<std::int32_t> parameter_count_of_core{0x248};
constexpr Field<std::int32_t> part_count_of_core{0x8};
}

using UpdateModel = std::int64_t (*)(std::uintptr_t character);
using ThreadData = std::uintptr_t (*)();
constexpr Field<std::uint32_t> random_state{0x28};

std::vector<std::uintptr_t> g_updated;
bool g_showing = false;

void save(SavedRanges& state, const Records& records, std::uintptr_t object)
{
    state.save(records.first.get(object), static_cast<std::size_t>(records.count.get(object)) * records.stride);
}

void save(SavedRanges& state, const Block& block, std::uintptr_t object)
{
    if (const std::uintptr_t address = block.pointer.get(object); address != 0) {
        state.save(address, block.size);
    }
}

void save_values(SavedRanges& state, std::uintptr_t values, std::int32_t count)
{
    state.save(values, static_cast<std::size_t>(count) * model::value_size);
}

void save_model(SavedRanges& state, std::uintptr_t object)
{
    const std::uintptr_t core = model::core.get(object);
    save(state, model::parts_not_in_model, object);
    save(state, model::parameters_not_in_model, object);
    save(state, model::saved_parameters, object);
    save_values(state, model::parameters.get(object), model::parameter_count_of_core.get(core));
    save_values(state, model::part_opacities.get(object), model::part_count_of_core.get(core));
}

void save_motions(SavedRanges& state, std::uintptr_t object)
{
    if (object == 0) {
        return;
    }
    state.save(object, manager::size);
    manager::motions.for_each(object, [&state](std::uintptr_t entry) {
        if (const auto playing = read<std::uintptr_t>(entry); playing != 0) {
            state.save(playing, motion::size);
        }
    });
}

void save_physics(SavedRanges& state, std::uintptr_t physics)
{
    if (physics != 0) {
        const std::uintptr_t object = rig::of_physics.get(physics);
        save(state, rig::outputs, object);
        save(state, rig::particles, object);
    }
}

void save_character(SavedRanges& state, std::uintptr_t object)
{
    state.save(object, character::size);
    save(state, character::eye_blink, object);
    save(state, character::breath, object);
    save(state, character::target_point, object);
    for (const Field<std::uintptr_t>& motions : character::motion_managers) {
        save_motions(state, motions.get(object));
    }
    save_physics(state, character::physics.get(object));
    save_model(state, character::model.get(object));
}

void on_step_loaded(safetyhook::Context& ctx)
{
    if (g_showing) {
        ctx.xmm9.f32[0] = half_a_frame;
    } else {
        g_updated.push_back(ctx.rsi);
    }
}

void on_motion_updated(safetyhook::Context& ctx)
{
    if (g_showing) {
        motion::finished.set(ctx.rdi, 0);
    }
}

constexpr std::array hooks{
    CodeHook{step_loaded, on_step_loaded},
    CodeHook{motion_updated, on_motion_updated},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

void show_halfway(std::uintptr_t object)
{
    SavedRanges state;
    save_character(state, object);
    state.save(random_state.at(function_at<ThreadData>(game::address(thread_data.rva))()), sizeof(std::uint32_t));
    character::starts_idle_motions.set(object, 0);
    function_at<UpdateModel>(game::address(update_model.rva))(object);
    state.restore();
}

}

bool install()
{
    return game::matches(update_model) && game::matches(thread_data) && install_all(hooks, g_hooks);
}

void start_frame()
{
    g_updated.clear();
}

void show_half_a_frame_ahead()
{
    g_showing = true;
    std::ranges::for_each(g_updated, show_halfway);
    g_showing = false;
}

}
