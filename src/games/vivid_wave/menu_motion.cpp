#include "games/vivid_wave/menu_motion.h"

#include "core/field_pose.h"
#include "games/vivid_wave/menu_motions.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <utility>

namespace dilemma::vivid_wave::menu_motion {

namespace {

using menu_motions::DrawnBy;
using menu_motions::KeptRange;
using menu_motions::Motion;

constexpr std::size_t most_records = 32;
constexpr std::size_t most_kept_bytes = 64;

using Step = std::uintptr_t (*)(std::uintptr_t object, std::uintptr_t second, std::uintptr_t third);

struct Record {
    const Motion* motion = nullptr;
    std::uintptr_t object = 0;
    std::uintptr_t second = 0;
    std::uintptr_t third = 0;
    std::array<std::uint8_t, most_kept_bytes> kept{};
    bool shown_ahead = false;
};

std::array<Record, most_records> g_records;
std::size_t g_record_count = 0;
bool g_replaying = false;
std::array<safetyhook::MidHook, menu_motions::motion_count> g_hooks;

std::span<Record> records()
{
    return std::span{g_records}.first(g_record_count);
}

void record(const Motion& motion, const safetyhook::Context& ctx)
{
    const std::span<Record> known = records();
    const auto same = std::ranges::find_if(
        known, [&](const Record& kept) { return kept.motion == &motion && kept.object == ctx.rcx; });
    if (same == known.end()) {
        if (g_record_count == g_records.size()) {
            return;
        }
        ++g_record_count;
    }
    const auto index = static_cast<std::size_t>(same - known.begin());
    g_records[index] = {.motion = &motion, .object = ctx.rcx, .second = ctx.rdx, .third = ctx.r8};
}

template <std::size_t Index> void on_step(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        record(menu_motions::all()[Index], ctx);
    }
}

template <std::size_t... Index>
constexpr std::array<safetyhook::MidHookFn, sizeof...(Index)> step_callbacks(std::index_sequence<Index...>)
{
    return {on_step<Index>...};
}

constexpr auto callbacks = step_callbacks(std::make_index_sequence<menu_motions::motion_count>{});

bool moves(const Record& record)
{
    return record.object != 0
        && (record.motion->follows_clips || std::ranges::any_of(record.motion->glides, [&](const Glide& glide) {
               return glides(glide, record.object);
           }));
}

template <typename Copy> void for_each_kept(Record& record, Copy copy)
{
    std::uint8_t* bytes = record.kept.data();
    for (const KeptRange& range : record.motion->kept) {
        copy(pointer_at(record.object + range.offset), bytes, range.size);
        bytes += range.size;
    }
}

void keep_fields(Record& record)
{
    for_each_kept(
        record, [](const void* field, std::uint8_t* bytes, std::size_t size) { std::memcpy(bytes, field, size); });
}

void restore_fields(Record& record)
{
    for_each_kept(
        record, [](void* field, const std::uint8_t* bytes, std::size_t size) { std::memcpy(field, bytes, size); });
}

template <typename Rewind> void step_again(Record& record, Rewind rewind)
{
    for (const Glide& glide : record.motion->glides) {
        rewind(glide, record.object);
    }
    game::Function<Step>{record.motion->step.rva}.get()(record.object, record.second, record.third);
    restore_fields(record);
}

void show_ahead(Record& record)
{
    keep_fields(record);
    if (record.motion->drawn_by == DrawnBy::step) {
        step_again(record, rewind_to_half_a_frame_ahead);
        return;
    }
    for (const Glide& glide : record.motion->glides) {
        advance_half_a_frame(glide, record.object);
    }
}

void show_again(Record& record)
{
    if (record.motion->drawn_by == DrawnBy::step) {
        step_again(record, rewind_a_frame);
    } else {
        restore_fields(record);
    }
}

}

bool install()
{
    const auto motions = menu_motions::all();
    if (!std::ranges::all_of(motions, [](const Motion& motion) { return game::matches(motion.step); })) {
        return false;
    }
    std::ranges::transform(motions, callbacks, g_hooks.begin(),
        [](const Motion& motion, safetyhook::MidHookFn callback) { return game::mid_hook_at(motion.step, callback); });
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void start_frame()
{
    g_record_count = 0;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(records(), block, size);
}

void show_half_a_frame_ahead()
{
    g_replaying = true;
    for (Record& record : records()) {
        if (moves(record)) {
            show_ahead(record);
            record.shown_ahead = true;
        }
    }
    g_replaying = false;
}

void show_frame_again()
{
    g_replaying = true;
    for (Record& record : records()) {
        if (record.shown_ahead && record.object != 0) {
            show_again(record);
        }
    }
    g_replaying = false;
}

bool replaying()
{
    return g_replaying;
}

}
