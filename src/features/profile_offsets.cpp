#include "features/profile_offsets.h"

#include "core/memory.h"

#include <array>
#include <atomic>

namespace dilemma::profile_offsets {

namespace {

using NodeCreateFn = int(__cdecl*)(int property, int parent, int type, const char* name, ...);
using SearchFn = int(__cdecl*)(int property, int node, const char* path);
using NodeReferFn = int(__cdecl*)(int property, int node, const char* path, int type, void* destination, int size);

constexpr const char* node_name = "dilemma";
constexpr std::array<const char*, play_offsets::settings> field_names{"audio_offset", "video_offset"};

namespace property_type {
constexpr int node = 1;
constexpr int s8 = 2;
}

std::array<std::atomic<int>, play_offsets::settings> g_current{};
std::array<std::atomic<int>, play_offsets::settings> g_loaded{};
std::atomic<bool> g_load_pending{false};

}

void append(std::uintptr_t node_create, int request)
{
    const auto create = function_at<NodeCreateFn>(node_create);
    const int node = create(0, request, property_type::node, node_name);
    if (node == 0) {
        return;
    }
    for (std::size_t setting = 0; setting < play_offsets::settings; ++setting) {
        create(0, node, property_type::s8, field_names[setting], g_current[setting].load());
    }
}

void read(std::uintptr_t search, std::uintptr_t node_refer, int response)
{
    const int node = function_at<SearchFn>(search)(0, response, node_name);
    const auto refer = function_at<NodeReferFn>(node_refer);
    for (std::size_t setting = 0; setting < play_offsets::settings; ++setting) {
        std::int8_t value = 0;
        if (node == 0 || refer(0, node, field_names[setting], property_type::s8, &value, sizeof(value)) < 0) {
            value = 0;
        }
        g_loaded[setting].store(value);
    }
    g_load_pending.store(true, std::memory_order_release);
}

void remember(const play_offsets::Values& values)
{
    for (std::size_t setting = 0; setting < play_offsets::settings; ++setting) {
        g_current[setting].store(values[setting]);
    }
}

std::optional<play_offsets::Values> take_loaded()
{
    if (!g_load_pending.exchange(false, std::memory_order_acquire)) {
        return std::nullopt;
    }
    play_offsets::Values values{};
    for (std::size_t setting = 0; setting < play_offsets::settings; ++setting) {
        values[setting] = g_loaded[setting].load();
    }
    return values;
}

}
