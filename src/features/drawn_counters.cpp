#include "features/drawn_counters.h"

#include "core/field_pose.h"

#include <algorithm>
#include <numeric>
#include <span>
#include <vector>

namespace dilemma::drawn_counters {

namespace {

struct Counter {
    std::uintptr_t object = 0;
    Field<std::int32_t> field{0};
    std::int32_t before = 0;
    std::int32_t after = 0;
};

std::vector<Counter> g_counters;
bool g_drawing_again = false;

auto known(std::uintptr_t object, Field<std::int32_t> field)
{
    return std::ranges::find_if(g_counters,
        [&](const Counter& counter) { return counter.object == object && counter.field.offset == field.offset; });
}

}

std::int32_t repeats(std::int32_t before, std::int32_t)
{
    return before;
}

std::int32_t halfway(std::int32_t before, std::int32_t after)
{
    return std::midpoint(before, after);
}

void start_frame()
{
    g_counters.clear();
    g_drawing_again = false;
}

void counts(std::uintptr_t object, Field<std::int32_t> counter, SecondDraw second_draw)
{
    const auto same = known(object, counter);
    if (!g_drawing_again) {
        if (same == g_counters.end()) {
            g_counters.push_back({.object = object, .field = counter, .before = counter.get(object)});
        }
    } else if (same != g_counters.end()) {
        counter.set(object, second_draw(same->before, same->after));
    }
}

void draw_again()
{
    g_drawing_again = true;
    for (Counter& counter : g_counters) {
        if (counter.object != 0) {
            counter.after = counter.field.get(counter.object);
        }
    }
}

bool drawing_again()
{
    return g_drawing_again;
}

void show_frame_again()
{
    if (!g_drawing_again) {
        return;
    }
    for (const Counter& counter : g_counters) {
        if (counter.object != 0) {
            counter.field.set(counter.object, counter.after);
        }
    }
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(std::span{g_counters}, block, size);
}

}
