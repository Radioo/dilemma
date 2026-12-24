#include "core/afp_frame_tags.h"

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace dilemma::afp_frame_tags {

namespace {

constexpr std::uint32_t type_mask = 0x7FE;
constexpr std::uint32_t script_tag = 122;
constexpr std::uint32_t place_tag = 127;
constexpr std::uint32_t remove_tag = 128;
constexpr std::uint32_t camera_tag = 136;

namespace descriptor {
constexpr Field<std::uintptr_t> records{0x8};
constexpr Field<std::uintptr_t> header{0x8 + sizeof(std::uintptr_t)};
}

namespace header {
constexpr Field<std::int32_t> frame_count{0x4};
constexpr Field<std::uint32_t> frame_table{0x10};
constexpr std::uint32_t first_tag_mask = 0xFFFFF;
constexpr std::uint32_t tag_count_shift = 20;
}

namespace tag {
constexpr std::uintptr_t size = 3 * sizeof(std::uintptr_t);
constexpr Field<std::uint16_t> type{0x0};
constexpr Field<std::uintptr_t> record{sizeof(std::uintptr_t)};
constexpr Field<std::uintptr_t> long_record{2 * sizeof(std::uintptr_t)};
}

namespace remove_record {
constexpr Field<std::uint16_t> depth{0x2};
constexpr Field<std::uint16_t> long_depth{0x4};
}

namespace place {
constexpr std::uint32_t moves = 0x1;
constexpr std::uint32_t character = 0x2;
constexpr std::uint32_t matrix = 0x4;
constexpr std::uint32_t color = 0x8;
constexpr std::uint32_t ratio = 0x10;
constexpr std::uint32_t name = 0x20;
constexpr std::uint32_t clip_depth = 0x40;
constexpr std::uint32_t clip_actions = 0x80;
constexpr std::uint32_t scale = 0x100;
constexpr std::uint32_t skew = 0x200;
constexpr std::uint32_t translation = 0x400;
constexpr std::uint32_t multiply_shorts = 0x800;
constexpr std::uint32_t add_shorts = 0x1000;
constexpr std::uint32_t multiply_bytes = 0x2000;
constexpr std::uint32_t add_bytes = 0x4000;
constexpr std::uint32_t filters = 0x10000;
constexpr std::uint32_t blend = 0x20000;
constexpr std::uint32_t short_scale = 0x40000;
constexpr std::uint32_t short_skew = 0x80000;
constexpr std::uint32_t class_name = 0x100000;
constexpr std::uint32_t anchor = 0x1000000;
constexpr std::uint32_t image = 0x2000000;
constexpr std::uint32_t in_3d = 0x4000000;
constexpr std::uint32_t translation_z = 0x8000000;
constexpr std::uint32_t matrix_3x3 = 0x10000000;
constexpr std::uint32_t more_flags = 0x80000000;
constexpr std::uint32_t anchor_z = 0x2;
constexpr std::uint32_t any_matrix = matrix | translation_z | matrix_3x3;
constexpr Field<std::uint32_t> flags{0x0};
constexpr Field<std::uint16_t> depth{0x4};
constexpr Field<std::uint16_t> end_frame{0x6};
constexpr std::uintptr_t fields = 0x8;
constexpr Field<std::uint32_t> actions_size{0x4};
constexpr Field<std::uint16_t> filters_size{0x2};
}

namespace camera_record {
constexpr std::uint16_t position = 0x1;
constexpr std::uint16_t focal = 0x2;
constexpr Field<std::uint16_t> flags{0x0};
constexpr Field<std::uint16_t> id{0x2};
constexpr std::uintptr_t fields = 0x4;
}

constexpr float per_1024 = 1.0f / 1024.0f;
constexpr float per_twip = 1.0f / 20.0f;
constexpr float per_byte = 1.0f / 255.0f;
constexpr float per_32768 = 1.0f / 32768.0f;
constexpr std::uintptr_t alignment = 4;

constexpr std::size_t xx = 0;
constexpr std::size_t xy = 1;
constexpr std::size_t yx = 4;
constexpr std::size_t yy = 5;
constexpr std::size_t tx = 12;
constexpr std::size_t ty = 13;
constexpr std::size_t tz = 14;
constexpr std::array<std::size_t, 9> cells_3x3{0, 1, 2, 4, 5, 6, 8, 9, 10};

class Reader {
public:
    explicit Reader(std::uintptr_t at) : m_at(at) {}

    template <typename T> T take()
    {
        const T value = read<T>(m_at);
        m_at += sizeof(T);
        return value;
    }
    template <typename T> float scaled(float factor) { return static_cast<float>(take<T>()) * factor; }
    void skip(std::uintptr_t bytes) { m_at += bytes; }
    void align() { m_at = (m_at + alignment - 1) & ~(alignment - 1); }
    [[nodiscard]] std::uintptr_t at() const { return m_at; }

private:
    std::uintptr_t m_at;
};

struct PlaceRecord {
    std::uint32_t flags = 0;
    std::uint32_t more_flags = 0;
    std::uint16_t character = 0;
    afp_pose::Matrix3d matrix = afp_pose::identity_matrix;
    std::array<float, 3> anchor{};
    afp_pose::ColorTransform color = afp_pose::identity_color;

    [[nodiscard]] bool has(std::uint32_t flag) const { return (flags & flag) != 0; }
};

void read_names(Reader& reader, PlaceRecord& record)
{
    if (record.has(place::more_flags)) {
        record.more_flags = reader.take<std::uint32_t>();
    }
    if (record.has(place::character)) {
        record.character = reader.take<std::uint16_t>();
    }
    for (const std::uint32_t flag : {place::ratio, place::name, place::clip_depth}) {
        if (record.has(flag)) {
            reader.skip(sizeof(std::uint16_t));
        }
    }
    if (record.has(place::blend)) {
        reader.skip(sizeof(std::uint8_t));
    }
    reader.align();
}

template <typename T> void read_pair(Reader& reader, float& first, float& second, float factor)
{
    first = reader.scaled<T>(factor);
    second = reader.scaled<T>(factor);
}

void read_packed_color(Reader& reader, std::span<float, afp_math::color_channels> channels)
{
    const auto bytes = reader.take<std::array<std::uint8_t, afp_math::color_channels>>();
    for (std::size_t i = 0; i < channels.size(); ++i) {
        channels[i] = static_cast<float>(bytes[bytes.size() - 1 - i]) * per_byte;
    }
}

void read_short_color(Reader& reader, std::span<float, afp_math::color_channels> channels)
{
    for (float& channel : channels) {
        channel = reader.scaled<std::int16_t>(per_byte);
    }
}

void read_color(Reader& reader, PlaceRecord& record)
{
    const std::span<float, afp_pose::color_size> color{record.color};
    const auto multiply = color.first<afp_math::color_channels>();
    const auto add = color.last<afp_math::color_channels>();
    if (record.has(place::multiply_shorts)) {
        read_short_color(reader, multiply);
    }
    if (record.has(place::add_shorts)) {
        read_short_color(reader, add);
    }
    if (record.has(place::multiply_bytes)) {
        read_packed_color(reader, multiply);
    }
    if (record.has(place::add_bytes)) {
        read_packed_color(reader, add);
    }
}

void read_anchor(Reader& reader, PlaceRecord& record)
{
    if (record.has(place::clip_actions)) {
        reader.skip(place::actions_size.get(reader.at()));
    }
    if (record.has(place::filters)) {
        reader.skip(place::filters_size.get(reader.at()));
    }
    if (record.has(place::anchor)) {
        read_pair<std::int32_t>(reader, record.anchor[0], record.anchor[1], per_twip);
    }
    if ((record.more_flags & place::anchor_z) != 0) {
        record.anchor[2] = reader.scaled<std::int32_t>(per_twip);
    }
    if (record.has(place::image)) {
        reader.skip(sizeof(std::uint32_t));
        record.anchor = {};
    }
}

void read_late_matrix(Reader& reader, PlaceRecord& record)
{
    if (record.has(place::short_scale)) {
        read_pair<std::int16_t>(reader, record.matrix[xx], record.matrix[yy], per_32768);
    }
    if (record.has(place::short_skew)) {
        read_pair<std::int16_t>(reader, record.matrix[xy], record.matrix[yx], per_32768);
    }
    if (record.has(place::class_name)) {
        reader.skip(sizeof(std::uint16_t));
    }
    reader.align();
    if (record.has(place::translation_z)) {
        record.matrix[tz] = reader.scaled<std::int32_t>(per_twip);
    }
    if (record.has(place::matrix_3x3)) {
        for (const std::size_t cell : cells_3x3) {
            record.matrix[cell] = reader.scaled<std::int32_t>(per_1024);
        }
    }
}

PlaceRecord read_place(std::uintptr_t address)
{
    PlaceRecord record{.flags = place::flags.get(address)};
    Reader reader(address + place::fields);
    read_names(reader, record);
    if (record.has(place::scale)) {
        read_pair<std::int32_t>(reader, record.matrix[xx], record.matrix[yy], per_1024);
    }
    if (record.has(place::skew)) {
        read_pair<std::int32_t>(reader, record.matrix[xy], record.matrix[yx], per_1024);
    }
    if (record.has(place::translation)) {
        read_pair<std::int32_t>(reader, record.matrix[tx], record.matrix[ty], per_twip);
    }
    read_color(reader, record);
    read_anchor(reader, record);
    read_late_matrix(reader, record);
    return record;
}

void place_in_3d(const PlaceRecord& record, afp_pose::Pose& pose)
{
    if (record.has(place::matrix)) {
        pose.matrix3d[tx] = record.matrix[tx];
        pose.matrix3d[ty] = record.matrix[ty];
    }
    if (record.has(place::translation_z)) {
        pose.matrix3d[tz] = record.matrix[tz];
    }
    if (record.has(place::matrix_3x3)) {
        for (const std::size_t cell : cells_3x3) {
            pose.matrix3d[cell] = record.matrix[cell];
        }
    }
}

void place_whole_matrix(const PlaceRecord& record, afp_pose::Pose& pose)
{
    if (pose.only_matrix3d) {
        pose.matrix3d = record.matrix;
    } else {
        pose.matrix = {record.matrix[xx], record.matrix[xy], record.matrix[yx], record.matrix[yy], record.matrix[tx],
            record.matrix[ty]};
    }
}

void keep_position(const afp_pose::Pose& before, afp_pose::Pose& pose)
{
    pose.matrix[afp_math::matrix_index::tx] = before.matrix[afp_math::matrix_index::tx];
    pose.matrix[afp_math::matrix_index::ty] = before.matrix[afp_math::matrix_index::ty];
    if (pose.only_matrix3d) {
        pose.matrix3d[tx] = before.matrix3d[tx];
        pose.matrix3d[ty] = before.matrix3d[ty];
    }
}

bool place_matrix(const PlaceRecord& record, const PlacedObject& object, afp_pose::Pose& pose)
{
    if (!record.has(place::any_matrix)) {
        return true;
    }
    if (record.has(place::in_3d)) {
        place_in_3d(record, pose);
        return pose.has_matrix3d;
    }
    const afp_pose::Pose before = pose;
    place_whole_matrix(record, pose);
    if (object.position_locked) {
        keep_position(before, pose);
    }
    return true;
}

bool replaces_character(const PlaceRecord& record, const PlacedObject& object)
{
    return record.has(place::character) && !object.sprite && record.character != object.character;
}

bool place_object(std::uintptr_t address, const PlacedObject& object, afp_pose::Pose& pose)
{
    const PlaceRecord record = read_place(address);
    if (!record.has(place::moves)) {
        return !object.script_created;
    }
    if (replaces_character(record, object) || !place_matrix(record, object, pose)) {
        return false;
    }
    if (record.has(place::anchor) && !object.direct_image) {
        pose.anchor = {record.anchor[0], record.anchor[1]};
    }
    if ((record.more_flags & place::anchor_z) != 0 && !object.direct_image) {
        pose.anchor_z = record.anchor[2];
    }
    if (record.has(place::color)) {
        pose.has_color = true;
        pose.color = record.color;
    }
    return true;
}

std::uint16_t removed_depth(std::uintptr_t remove)
{
    const std::uintptr_t long_record = tag::long_record.get(remove);
    return long_record != 0 ? remove_record::long_depth.get(long_record)
                            : remove_record::depth.get(tag::record.get(remove));
}

template <typename Visit> bool visit_tags(std::uintptr_t tags, int frame, Visit visit)
{
    const std::uintptr_t header = descriptor::header.get(tags);
    const std::uintptr_t table = header + header::frame_table.get(header);
    const auto entry = read<std::uint32_t>(table + static_cast<std::uintptr_t>(frame) * sizeof(std::uint32_t));
    const std::uintptr_t first = descriptor::records.get(tags) + (entry & header::first_tag_mask) * tag::size;
    const std::uintptr_t end = first + (entry >> header::tag_count_shift) * tag::size;
    for (std::uintptr_t at = first; at != end; at += tag::size) {
        if (!visit(at)) {
            return false;
        }
    }
    return true;
}

bool apply_frame(std::uintptr_t tags, int frame, const PlacedObject& object, NextPose& next)
{
    return visit_tags(tags, frame, [&](std::uintptr_t at) {
        const std::uint32_t type = tag_type(at);
        if (type == remove_tag) {
            return std::cmp_not_equal(removed_depth(at), next.pose.depth);
        }
        const std::uintptr_t record = tag::record.get(at);
        if (type != place_tag || std::cmp_not_equal(place::depth.get(record), next.pose.depth)
            || std::cmp_less_equal(place::end_frame.get(record), frame)) {
            return true;
        }
        next.placed = true;
        return place_object(record, object, next.pose);
    });
}

void apply_camera_record(std::uintptr_t record, afp_pose::Camera& camera)
{
    const std::uint16_t flags = camera_record::flags.get(record);
    Reader reader(record + camera_record::fields);
    std::array<float, 3> position{};
    if ((flags & camera_record::position) != 0) {
        for (float& coordinate : position) {
            coordinate = reader.scaled<std::int32_t>(per_twip);
        }
    }
    if ((flags & camera_record::focal) != 0) {
        camera[0] = reader.scaled<std::int32_t>(per_twip);
    }
    if ((flags & camera_record::position) != 0) {
        const auto [x, y, z] = position;
        camera = {camera[0], x, y, camera[0] + z, x + x, y + y};
    }
}

void apply_camera_tags(const Step& step, std::uint16_t camera_id, afp_pose::Camera& camera)
{
    visit_tags(step.tags, step.frame, [&](std::uintptr_t at) {
        const std::uintptr_t record = tag::record.get(at);
        if (tag_type(at) == camera_tag && camera_record::id.get(record) == camera_id) {
            apply_camera_record(record, camera);
        }
        return true;
    });
}

}

std::uint32_t tag_type(std::uintptr_t tag)
{
    return (tag::type.get(tag) & type_mask) >> 1;
}

int frame_count(std::uintptr_t tags)
{
    return header::frame_count.get(descriptor::header.get(tags));
}

bool runs_script(const Step& step)
{
    for (int frame = step.frame + 1; frame <= step.frame + step.frames; ++frame) {
        if (!visit_tags(step.tags, frame, [](std::uintptr_t at) { return tag_type(at) != script_tag; })) {
            return true;
        }
    }
    return false;
}

std::optional<NextPose> pose_after(const Step& step, const PlacedObject& object, const afp_pose::Pose& now)
{
    NextPose next{.pose = now};
    for (int frame = step.frame + 1; frame <= step.frame + step.frames; ++frame) {
        if (!apply_frame(step.tags, frame, object, next)) {
            return std::nullopt;
        }
    }
    return next;
}

afp_pose::Camera camera_after(const Step& step, std::uint16_t camera_id, const afp_pose::Camera& now)
{
    afp_pose::Camera camera = now;
    for (int frame = step.frame + 1; frame <= step.frame + step.frames; ++frame) {
        apply_camera_tags({.tags = step.tags, .frame = frame}, camera_id, camera);
    }
    return camera;
}

}
