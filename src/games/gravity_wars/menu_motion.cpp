#include "games/gravity_wars/menu_motion.h"

#include "games/gravity_wars/menu_motions.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <utility>

namespace dilemma::gravity_wars::menu_motion {

namespace {

using menu_motions::Holder;
using menu_motions::KeptRange;
using menu_motions::Motion;
using register_calls::RecordedCall;

constexpr std::size_t most_records = 32;
constexpr std::size_t most_slides = 8;
constexpr std::size_t most_kept_bytes = 64;

struct Record {
    const Motion* motion = nullptr;
    std::uintptr_t object = 0;
    RecordedCall call;
    std::array<std::uint8_t, most_kept_bytes> kept{};
    bool shown_ahead = false;
};

std::array<Record, most_records> g_records;
std::size_t g_record_count = 0;
std::array<FieldPose, most_slides> g_slides;
std::size_t g_slide_count = 0;
bool g_replaying = false;
std::array<safetyhook::MidHook, menu_motions::most_motions> g_hooks;

std::span<Record> records()
{
    return std::span{g_records}.first(g_record_count);
}

std::span<FieldPose> slides()
{
    return std::span{g_slides}.first(g_slide_count);
}

std::uintptr_t object_of(Holder holder, const safetyhook::Context& ctx)
{
    switch (holder) {
    case Holder::eax:
        return ctx.eax;
    case Holder::ecx:
        return ctx.ecx;
    case Holder::ebp:
        return ctx.ebp;
    case Holder::esi:
        return ctx.esi;
    case Holder::argument:
        break;
    }
    return read<std::uintptr_t>(ctx.esp + sizeof(std::uintptr_t));
}

RecordedCall call_of(const Motion& motion, std::uintptr_t object, const safetyhook::Context& ctx)
{
    RecordedCall call{.eax = ctx.eax, .ecx = ctx.ecx, .edx = ctx.edx, .ebx = ctx.ebx, .esi = ctx.esi, .edi = ctx.edi};
    if (motion.holder == Holder::ebp) {
        call.first = object;
        return call;
    }
    call.first = read<std::uintptr_t>(ctx.esp + sizeof(std::uintptr_t));
    call.second = read<std::uintptr_t>(ctx.esp + 2 * sizeof(std::uintptr_t));
    return call;
}

void record(const Motion& motion, const safetyhook::Context& ctx)
{
    const std::uintptr_t object = object_of(motion.holder, ctx);
    const std::span<Record> known = records();
    const auto same = std::ranges::find_if(
        known, [&](const Record& kept) { return kept.motion == &motion && kept.object == object; });
    if (same == known.end()) {
        if (g_record_count == g_records.size()) {
            return;
        }
        ++g_record_count;
    }
    const auto index = static_cast<std::size_t>(same - known.begin());
    g_records[index].motion = &motion;
    g_records[index].object = object;
    g_records[index].call = call_of(motion, object, ctx);
    g_records[index].shown_ahead = false;
}

template <std::size_t Index> void on_step(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        record(menu_motions::of_this_edition()[Index], ctx);
    }
}

template <std::size_t... Index>
constexpr std::array<safetyhook::MidHookFn, sizeof...(Index)> step_callbacks(std::index_sequence<Index...>)
{
    return {on_step<Index>...};
}

constexpr auto callbacks = step_callbacks(std::make_index_sequence<menu_motions::most_motions>{});

bool drawn_from_fields(const Record& record)
{
    return record.motion->step_again == menu_motions::drawn_from_fields;
}

bool moves(const Record& record)
{
    return record.object != 0
        && (record.motion->follows_clips || std::ranges::contains(slides(), record.object, &FieldPose::object)
            || std::ranges::any_of(
                record.motion->glides, [&](const Glide& glide) { return glides(glide, record.object); }));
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
    register_calls::eax_of_recorded_call(game::address(record.motion->step_again), record.call);
    restore_fields(record);
}

void show_ahead(Record& record)
{
    keep_fields(record);
    if (!drawn_from_fields(record)) {
        step_again(record,
            record.motion->rows_follow_a_frame_later ? rewind_to_half_a_frame_behind : rewind_to_half_a_frame_ahead);
        return;
    }
    for (const Glide& glide : record.motion->glides) {
        advance_half_a_frame(glide, record.object);
    }
}

void show_again(Record& record)
{
    if (drawn_from_fields(record)) {
        restore_fields(record);
    } else {
        step_again(record, rewind_a_frame);
    }
}

}

bool install()
{
    const std::span<const Motion> motions = menu_motions::of_this_edition();
    if (!std::ranges::all_of(motions, [](const Motion& motion) { return game::matches(motion.step); })) {
        return false;
    }
    bool all_installed = true;
    for (std::size_t i = 0; i < motions.size(); ++i) {
        g_hooks[i] = game::mid_hook_at(motions[i].step, callbacks[i]);
        all_installed = all_installed && static_cast<bool>(g_hooks[i]);
    }
    return all_installed;
}

void start_frame()
{
    g_record_count = 0;
    g_slide_count = 0;
}

void slide(const FieldPose& pose)
{
    if (g_slide_count < g_slides.size()) {
        g_slides[g_slide_count] = pose;
        ++g_slide_count;
    }
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(records(), block, size);
    forget_objects_in(slides(), block, size);
}

void show_half_a_frame_ahead()
{
    g_replaying = true;
    write_poses(slides(), &FieldPose::halfway);
    for (Record& record : records()) {
        if (moves(record)) {
            show_ahead(record);
            record.shown_ahead = true;
        }
    }
    write_poses(slides(), &FieldPose::shown);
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
