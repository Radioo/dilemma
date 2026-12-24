#include "features/profile_settings.h"

#include "core/memory.h"
#include "features/fast_slow_options.h"
#include "features/play_offsets.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>

namespace dilemma::profile_settings {

namespace {

using NodeCreateFn
    = std::uintptr_t(__cdecl*)(std::uintptr_t property, std::uintptr_t parent, int type, const char* name, ...);
using SearchFn = std::uintptr_t(__cdecl*)(std::uintptr_t property, std::uintptr_t node, const char* path);
using NodeReferFn = int(__cdecl*)(
    std::uintptr_t property, std::uintptr_t node, const char* path, int type, void* destination, int size);

constexpr std::size_t setting_count = 6;
constexpr const char* node_name = "dilemma";

struct Saved {
    const char* name;
    int (*get)();
    void (*set)(int value);
    std::atomic<int> current;
    std::atomic<int> loaded;
};

template <int fast_slow_options::Choices::* Choice> int choice()
{
    return fast_slow_options::choices().*Choice;
}

template <int fast_slow_options::Choices::* Choice> void set_choice(int value)
{
    fast_slow_options::Choices choices = fast_slow_options::choices();
    choices.*Choice = value;
    fast_slow_options::choose(choices);
}

std::array<Saved, setting_count> g_saved{{
    {"audio_offset", play_offsets::value_of<play_offsets::audio>, play_offsets::set_value<play_offsets::audio>},
    {"video_offset", play_offsets::value_of<play_offsets::video>, play_offsets::set_value<play_offsets::video>},
    {"fast_slow_place", choice<&fast_slow_options::Choices::place>, set_choice<&fast_slow_options::Choices::place>},
    {"fast_slow_words", choice<&fast_slow_options::Choices::words>, set_choice<&fast_slow_options::Choices::words>},
    {"fast_slow_ms", choice<&fast_slow_options::Choices::milliseconds>,
        set_choice<&fast_slow_options::Choices::milliseconds>},
    {"fast_slow_swapped", choice<&fast_slow_options::Choices::swapped>,
        set_choice<&fast_slow_options::Choices::swapped>},
}};

namespace property_type {
constexpr int node = 1;
constexpr int s8 = 2;
}

std::atomic<bool> g_load_pending{false};
bool g_in_credit = false;

void load()
{
    const bool pending = g_load_pending.exchange(false, std::memory_order_acquire);
    for (const Saved& saved : g_saved) {
        saved.set(pending ? saved.loaded.load() : 0);
    }
    remember();
}

}

void append(std::uintptr_t node_create, std::uintptr_t request)
{
    const auto create = function_at<NodeCreateFn>(node_create);
    const std::uintptr_t node = create(0, request, property_type::node, node_name);
    if (node == 0) {
        return;
    }
    for (const Saved& saved : g_saved) {
        create(0, node, property_type::s8, saved.name, saved.current.load());
    }
}

void read(std::uintptr_t search, std::uintptr_t node_refer, std::uintptr_t response)
{
    const std::uintptr_t node = function_at<SearchFn>(search)(0, response, node_name);
    const auto refer = function_at<NodeReferFn>(node_refer);
    for (Saved& saved : g_saved) {
        std::int8_t value = 0;
        if (node == 0 || refer(0, node, saved.name, property_type::s8, &value, sizeof(value)) < 0) {
            value = 0;
        }
        saved.loaded.store(value);
    }
    g_load_pending.store(true, std::memory_order_release);
}

void remember()
{
    for (Saved& saved : g_saved) {
        saved.current.store(saved.get());
    }
}

void load_once_per_credit()
{
    if (!g_in_credit) {
        load();
    }
}

void start_credit()
{
    load_once_per_credit();
    g_in_credit = true;
}

void end_credit()
{
    g_in_credit = false;
}

}
