#include "core/afp_frame_tags.h"
#include "support/afp_timeline.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace {

namespace tags = dilemma::afp_frame_tags;
namespace pose = dilemma::afp_pose;
using namespace dilemma::afp_timeline_support;
using Catch::Approx;

constexpr std::uint16_t depth = 7;
constexpr std::uint16_t last_frame = 99;
constexpr tags::PlacedObject bitmap{.character = 12};

Record place(std::uint32_t flags, std::uint16_t at_depth = depth, std::uint16_t end = last_frame)
{
    Record record;
    record.add(flags).add(at_depth).add(end);
    return record;
}

pose::Pose pose_2d()
{
    pose::Pose now;
    now.depth = depth;
    now.matrix = dilemma::afp_math::identity;
    return now;
}

pose::Pose pose_4x4()
{
    pose::Pose now;
    now.depth = depth;
    now.has_matrix3d = true;
    now.only_matrix3d = true;
    now.matrix3d = pose::identity_matrix;
    return now;
}

pose::Pose moved(const std::optional<pose::Pose>& next)
{
    return next.value_or(pose::Pose{});
}

std::optional<pose::Pose> after_record(
    const Record& record, const pose::Pose& now, const tags::PlacedObject& object = bitmap)
{
    Timeline timeline;
    timeline.frame().frame().tag(place_tag, record);
    return tags::pose_after({.tags = timeline.descriptor(), .frame = 0, .frames = 1}, object, now)
        .transform([](const tags::NextPose& next) { return next.pose; });
}

}

TEST_CASE("a move record replaces the whole matrix")
{
    const Record record = place(0x505).add(2048).add(512).add(200).add(-40);
    pose::Pose now = pose_2d();
    now.matrix[1] = 5.0f;
    const pose::Pose next = moved(after_record(record, now));
    CHECK(next.matrix == dilemma::afp_math::Matrix{2.0f, 0.0f, 0.0f, 0.5f, 10.0f, -2.0f});
    const pose::Pose next_4x4 = moved(after_record(record, pose_4x4()));
    CHECK(next_4x4.matrix3d[0] == 2.0f);
    CHECK(next_4x4.matrix3d[5] == 0.5f);
    CHECK(next_4x4.matrix3d[12] == 10.0f);
    CHECK(next_4x4.matrix3d[13] == -2.0f);
}

TEST_CASE("a frame without a record for the object leaves its pose alone")
{
    Timeline timeline;
    timeline.frame().frame().tag(place_tag, place(0x405, depth + 1).add(200).add(200));
    const pose::Pose now = pose_2d();
    const auto next = tags::pose_after({.tags = timeline.descriptor(), .frame = 0, .frames = 1}, bitmap, now)
                          .value_or(tags::NextPose{.placed = true});
    CHECK(next.pose == now);
    CHECK_FALSE(next.placed);
}

TEST_CASE("two frames ahead applies both frames in order")
{
    Timeline timeline;
    timeline.frame();
    timeline.frame().tag(place_tag, place(0x405).add(200).add(0));
    timeline.frame().tag(place_tag, place(0x405).add(400).add(0));
    const auto next = tags::pose_after({.tags = timeline.descriptor(), .frame = 0, .frames = 2}, bitmap, pose_2d())
                          .value_or(tags::NextPose{});
    CHECK(next.pose.matrix[4] == 20.0f);
    CHECK(next.placed);
}

TEST_CASE("a record whose placement has already ended is not applied")
{
    const pose::Pose now = pose_2d();
    CHECK(after_record(place(0x405, depth, 1).add(200).add(0), now) == now);
}

TEST_CASE("a removed object has no next pose")
{
    Timeline timeline;
    timeline.frame().frame().tag(remove_tag, Record{}.add(std::uint16_t{0}).add(depth));
    CHECK_FALSE(tags::pose_after({.tags = timeline.descriptor(), .frame = 0, .frames = 1}, bitmap, pose_2d()));
}

TEST_CASE("a record that changes the character has no next pose, one that repeats it does")
{
    const Record other = place(0x3).add(std::uint16_t{13}).add(std::uint16_t{0});
    const Record same = place(0x3).add(std::uint16_t{12}).add(std::uint16_t{0});
    CHECK_FALSE(after_record(other, pose_2d()));
    CHECK(after_record(same, pose_2d()));
    CHECK(after_record(other, pose_2d(), {.character = 12, .sprite = true}));
}

TEST_CASE("a placement without the move flag is ignored by the object that is already there")
{
    const Record record = place(0x404).add(200).add(0);
    const pose::Pose now = pose_2d();
    CHECK(after_record(record, now) == now);
    CHECK_FALSE(after_record(record, now, {.character = 12, .script_created = true}));
}

TEST_CASE("colours are read from shorts and from packed bytes")
{
    const pose::Pose shorts = moved(after_record(
        place(0x809).add(std::int16_t{255}).add(std::int16_t{0}).add(std::int16_t{51}).add(std::int16_t{510}),
        pose_2d()));
    CHECK(shorts.has_color);
    CHECK(shorts.color[0] == Approx(1.0f));
    CHECK(shorts.color[1] == 0.0f);
    CHECK(shorts.color[2] == Approx(0.2f));
    CHECK(shorts.color[3] == Approx(2.0f));
    CHECK(shorts.color[4] == 0.0f);
    const pose::Pose bytes = moved(after_record(place(0x2009).add(0xFF003380U), pose_2d()));
    CHECK(bytes.color[0] == Approx(1.0f));
    CHECK(bytes.color[1] == 0.0f);
    CHECK(bytes.color[2] == Approx(0.2f));
    CHECK(bytes.color[3] == Approx(128.0f / 255.0f));
}

TEST_CASE("fields before the anchor are skipped by their own sizes")
{
    const Record record = place(0x10200F1)
                              .add(std::uint16_t{1})
                              .add(std::uint16_t{2})
                              .add(std::uint16_t{3})
                              .add(std::uint8_t{4})
                              .add(std::uint8_t{0})
                              .add(0)
                              .add(12)
                              .add(0)
                              .add(60)
                              .add(80);
    const pose::Pose next = moved(after_record(record, pose_2d()));
    CHECK(next.anchor == std::array{3.0f, 4.0f});
    const pose::Pose image = moved(after_record(record, pose_2d(), {.character = 12, .direct_image = true}));
    CHECK(image.anchor == std::array{0.0f, 0.0f});
}

TEST_CASE("a 3D record writes only the parts it carries")
{
    pose::Pose now = pose_4x4();
    now.matrix3d[0] = 3.0f;
    now.matrix3d[12] = 8.0f;
    const pose::Pose next = moved(after_record(place(0xC000001).add(100), now));
    CHECK(next.matrix3d[0] == 3.0f);
    CHECK(next.matrix3d[12] == 8.0f);
    CHECK(next.matrix3d[14] == 5.0f);
    CHECK_FALSE(after_record(place(0xC000001).add(100), pose_2d()));
}

TEST_CASE("an object whose position the game locked keeps it")
{
    pose::Pose now = pose_2d();
    now.matrix[4] = 30.0f;
    const pose::Pose next = moved(after_record(
        place(0x505).add(2048).add(2048).add(200).add(200), now, {.character = 12, .position_locked = true}));
    CHECK(next.matrix[0] == 2.0f);
    CHECK(next.matrix[4] == 30.0f);
    CHECK(next.matrix[5] == 0.0f);
}

TEST_CASE("only a step into a frame with a script runs one")
{
    Timeline timeline;
    timeline.frame().frame().frame().tag(script_tag, Record{}.add(0)).frame();
    const std::uintptr_t descriptor = timeline.descriptor();
    CHECK_FALSE(tags::runs_script({.tags = descriptor, .frame = 0, .frames = 1}));
    CHECK(tags::runs_script({.tags = descriptor, .frame = 1, .frames = 1}));
    CHECK(tags::runs_script({.tags = descriptor, .frame = 0, .frames = 2}));
    CHECK_FALSE(tags::runs_script({.tags = descriptor, .frame = 2, .frames = 1}));
}

TEST_CASE("a camera record moves the camera with its id")
{
    Timeline timeline;
    timeline.frame().frame().tag(
        camera_tag, Record{}.add(std::uint16_t{3}).add(std::uint16_t{1}).add(200).add(400).add(20).add(2000));
    const tags::Step step{.tags = timeline.descriptor(), .frame = 0, .frames = 1};
    const pose::Camera now{50.0f, 0.0f, 0.0f, 50.0f, 0.0f, 0.0f};
    CHECK(tags::camera_after(step, 1, now) == pose::Camera{100.0f, 10.0f, 20.0f, 101.0f, 20.0f, 40.0f});
    CHECK(tags::camera_after(step, 2, now) == now);
}
