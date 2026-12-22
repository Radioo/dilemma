#include "features/placing_steps.h"

#include "core/field_pose.h"

#include <optional>
#include <vector>

namespace dilemma::placing_steps {

namespace {

struct RecordedStep {
    std::uintptr_t object = 0;
    Step step;
    std::optional<PlacedWords> frame;
    PlacedWords frame_end{};
    PlacedWords shown{};
    bool placed_by_motion = false;

    [[nodiscard]] PlacedWords words() const { return step.placed.get(object); }
    void set_words(const PlacedWords& words) const
    {
        PlacedWords kept = this->words();
        for (std::size_t i = 0; i < kept.size(); ++i) {
            if ((*step.kinds)[i] != clip_follow::WordKind::not_placed) {
                kept[i] = words[i];
            }
        }
        step.placed.set(object, kept);
    }
};

bool g_recording = false;
std::vector<RecordedStep> g_steps;

RecordedStep* recorded(std::uintptr_t object)
{
    const auto step = std::ranges::find(g_steps, object, &RecordedStep::object);
    return step != g_steps.end() ? &*step : nullptr;
}

PlacedWords place_again(const RecordedStep& recorded)
{
    recorded.step.place();
    return recorded.words();
}

PlacedWords placed_halfway(const RecordedStep& recorded)
{
    if (recorded.placed_by_motion) {
        return recorded.words();
    }
    PlacedWords halfway = place_again(recorded);
    clip_follow::trail_words(
        halfway, {.frame = *recorded.frame, .frame_end = recorded.frame_end, .kinds = *recorded.step.kinds});
    return halfway;
}

void place_halfway(const RecordedStep& recorded)
{
    PlacedWords halfway = placed_halfway(recorded);
    clip_follow::keep_later_changes(halfway, {.frame = *recorded.frame, .shown = recorded.shown});
    recorded.set_words(halfway);
}

void keep_displayed_places(RecordedStep& recorded)
{
    recorded.shown = recorded.words();
    if (recorded.frame) {
        recorded.frame_end = place_again(recorded);
        recorded.set_words(recorded.shown);
    }
}

}

void start_frame()
{
    g_steps.clear();
    g_recording = true;
}

void record(const Step& step)
{
    if (g_recording && recorded(step.object) == nullptr) {
        g_steps.push_back({.object = step.object, .step = step});
    }
}

void frame_placed(std::uintptr_t object)
{
    if (RecordedStep* step = recorded(object); g_recording && step != nullptr) {
        step->frame = step->words();
    }
}

void motion_placed(std::uintptr_t object)
{
    if (RecordedStep* step = recorded(object); step != nullptr) {
        step->placed_by_motion = true;
    }
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(std::span{g_steps}, block, size);
}

void frame_displayed()
{
    g_recording = false;
    for (RecordedStep& step : g_steps) {
        if (step.object != 0) {
            keep_displayed_places(step);
        }
    }
}

void show_half_a_frame_ahead()
{
    for (const RecordedStep& step : g_steps) {
        if (step.object != 0 && step.frame) {
            place_halfway(step);
        }
    }
}

void show_frame_again()
{
    for (const RecordedStep& step : g_steps) {
        if (step.object != 0 && step.frame) {
            step.set_words(step.shown);
        }
    }
}

}
