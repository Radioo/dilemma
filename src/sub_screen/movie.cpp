#include "sub_screen/movie.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"
#include "sub_screen/movie_script.h"

#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::uint32_t magic = 0x41503200;
constexpr std::uint32_t magic_mask = 0x7F7F7F00;

namespace header {
constexpr std::size_t name = 10;
constexpr std::size_t left = 16;
constexpr std::size_t right = 18;
constexpr std::size_t top = 20;
constexpr std::size_t bottom = 22;
constexpr std::size_t root = 36;
constexpr std::size_t strings = 48;
constexpr std::size_t strings_size = 52;
}

namespace container {
constexpr std::size_t label_count = 2;
constexpr std::size_t frame_count = 4;
constexpr std::size_t tag_count = 8;
constexpr std::size_t labels = 12;
constexpr std::size_t frames = 16;
constexpr std::size_t tags = 20;
constexpr std::size_t script_label_count = 24;
constexpr std::uint16_t has_script_labels = 0x4;
constexpr std::size_t label_size = 4;
constexpr std::size_t frame_size = 4;
constexpr unsigned first_tag_mask = 0xFFFFF;
constexpr unsigned frame_count_shift = 20;
}

namespace tag {
constexpr std::size_t header_size = 4;
constexpr unsigned code_shift = 22;
constexpr unsigned size_mask = 0x3FFFFF;
constexpr unsigned sprite = 121;
constexpr unsigned action = 122;
constexpr unsigned place = 127;
constexpr unsigned remove = 128;
constexpr unsigned image = 131;
constexpr unsigned shape = 132;
constexpr std::size_t sprite_container = 8;
constexpr std::size_t id = 2;
constexpr std::size_t image_id = 4;
constexpr std::size_t image_name = 6;
}

namespace flag {
constexpr std::uint32_t update = 0x1;
constexpr std::uint32_t character = 0x2;
constexpr std::uint32_t use_matrix = 0x4;
constexpr std::uint32_t use_color = 0x8;
constexpr std::uint32_t ratio = 0x10;
constexpr std::uint32_t name = 0x20;
constexpr std::uint32_t clip_depth = 0x40;
constexpr std::uint32_t events = 0x80;
constexpr std::uint32_t scale = 0x100;
constexpr std::uint32_t skew = 0x200;
constexpr std::uint32_t translation = 0x400;
constexpr std::uint32_t multiply = 0x800;
constexpr std::uint32_t add = 0x1000;
constexpr std::uint32_t packed_multiply = 0x2000;
constexpr std::uint32_t packed_add = 0x4000;
constexpr std::uint32_t filters = 0x10000;
constexpr std::uint32_t blend = 0x20000;
constexpr std::uint32_t short_scale = 0x40000;
constexpr std::uint32_t short_skew = 0x80000;
constexpr std::uint32_t origin = 0x1000000;
constexpr std::uint32_t geometry = 0x2000000;
}

constexpr float fixed_unit = 1.0F / 1024.0F;
constexpr float short_unit = 1.0F / 32768.0F;
constexpr float position_unit = 0.05F;
constexpr std::uint32_t load_event = 1;
constexpr unsigned word_bytes = 2;
constexpr unsigned long_bytes = 4;

std::string unscrambled(std::span<const std::uint8_t> table)
{
    constexpr std::uint8_t scrambled = 0x80;
    std::string text(table.begin(), table.end());
    if (!table.empty() && table.front() == scrambled) {
        for (std::size_t at = 0; at < text.size(); ++at) {
            text[at] = static_cast<char>(static_cast<std::uint8_t>(table[at] - scrambled - at));
        }
    }
    return text;
}

class Strings {
public:
    explicit Strings(const ByteView& file)
        : m_text(unscrambled(file.bytes(file.u32(header::strings), file.u32(header::strings_size))))
    {
    }

    [[nodiscard]] std::string at(std::uint16_t reference) const
    {
        constexpr unsigned low_mask = 0xFFFC;
        constexpr unsigned high_mask = 0x3;
        constexpr unsigned high_shift = 16;
        const std::size_t offset = (reference & low_mask) | ((reference & high_mask) << high_shift);
        if (offset >= m_text.size()) {
            throw BadData("a string outside the string table");
        }
        return m_text.c_str() + offset;
    }

private:
    std::string m_text;
};

Commands read_commands(const ByteView& script, const Strings& strings)
{
    constexpr std::size_t string_list = 2;
    constexpr std::uint8_t has_strings = 0x1;
    std::vector<std::string> names;
    std::size_t at = string_list;
    if ((script.u8(1) & has_strings) != 0) {
        const std::size_t count = script.u16(at);
        at += word_bytes;
        for (std::size_t name = 0; name < count; ++name, at += word_bytes) {
            names.push_back(strings.at(script.u16(at)));
        }
    }
    return read_script(script.from(at), names);
}

class PlacementReader {
public:
    PlacementReader(ByteView tag, const Strings& strings) : m_tag(tag), m_strings(&strings), m_flags(tag.u32(0))
    {
        constexpr std::uint32_t extended = 0x80000000;
        m_at = tag::sprite_container + (has(extended) ? long_bytes : 0);
    }

    Placement run()
    {
        constexpr std::size_t depth_field = 4;
        constexpr std::size_t end_field = 6;
        m_placement.depth = m_tag.u16(depth_field);
        m_placement.end_frame = m_tag.u16(end_field);
        m_placement.update = has(flag::update);
        read_identity();
        read_matrix();
        read_color();
        read_events();
        read_tail();
        if (has(flag::use_matrix)) {
            m_placement.matrix = m_matrix;
        }
        return std::move(m_placement);
    }

private:
    [[nodiscard]] bool has(std::uint32_t bit) const { return (m_flags & bit) != 0; }

    std::uint16_t take_word()
    {
        const std::uint16_t value = m_tag.u16(m_at);
        m_at += word_bytes;
        return value;
    }

    float take_long(float unit)
    {
        const auto value = static_cast<float>(m_tag.s32(m_at));
        m_at += long_bytes;
        return value * unit;
    }

    float take_short(float unit) { return static_cast<float>(static_cast<std::int16_t>(take_word())) * unit; }

    void align() { m_at = (m_at + long_bytes - 1) & ~std::size_t{long_bytes - 1}; }

    void read_identity()
    {
        if (has(flag::character)) {
            m_placement.character = take_word();
        }
        if (has(flag::ratio)) {
            take_word();
        }
        if (has(flag::name)) {
            m_placement.name = m_strings->at(take_word());
        }
        if (has(flag::clip_depth)) {
            take_word();
        }
        if (has(flag::blend)) {
            m_placement.blend = m_tag.u8(m_at++);
        }
        align();
    }

    void read_matrix()
    {
        using namespace afp_math::matrix_index;
        if (has(flag::scale)) {
            m_matrix[a] = take_long(fixed_unit);
            m_matrix[d] = take_long(fixed_unit);
        }
        if (has(flag::skew)) {
            m_matrix[b] = take_long(fixed_unit);
            m_matrix[c] = take_long(fixed_unit);
        }
        if (has(flag::translation)) {
            m_matrix[tx] = take_long(position_unit);
            m_matrix[ty] = take_long(position_unit);
        }
    }

    void read_color()
    {
        afp_math::Channels color{1.0F, 1.0F, 1.0F, 1.0F};
        constexpr float unit = 1.0F / static_cast<float>(units::low_byte_mask);
        if (has(flag::multiply)) {
            for (float& channel : color) {
                channel = take_short(unit);
            }
        }
        if (has(flag::add)) {
            m_at += color.size() * word_bytes;
        }
        if (has(flag::packed_multiply)) {
            for (float& channel : color) {
                channel = static_cast<float>(m_tag.u8(m_at++)) * unit;
            }
        }
        if (has(flag::packed_add)) {
            m_at += long_bytes;
        }
        if (has(flag::use_color)) {
            m_placement.color = color;
        }
    }

    void read_events()
    {
        if (has(flag::events)) {
            read_event_block();
        }
        if (has(flag::filters)) {
            m_at += m_tag.u16(m_at + word_bytes);
        }
    }

    void read_event_block()
    {
        constexpr std::size_t size_field = 4;
        constexpr std::size_t count_field = 10;
        constexpr std::size_t first_event = 12;
        constexpr std::size_t event_size = 8;
        constexpr std::size_t code_field = 6;
        const ByteView block = m_tag.part(m_at, m_tag.u32(m_at + size_field));
        for (std::size_t event = 0; event < block.u16(count_field); ++event) {
            const std::size_t at = first_event + event * event_size;
            if ((block.u32(at) & load_event) != 0) {
                m_placement.on_load.append_range(
                    read_commands(block.from(at + block.u16(at + code_field)), *m_strings));
            }
        }
        m_at += block.size();
    }

    void read_tail()
    {
        using namespace afp_math::matrix_index;
        if (has(flag::origin)) {
            const float x = take_long(position_unit);
            m_placement.origin = Point{.x = x, .y = take_long(position_unit)};
        }
        if (has(flag::geometry)) {
            m_at += long_bytes;
        }
        if (has(flag::short_scale)) {
            m_matrix[a] = take_short(short_unit);
            m_matrix[d] = take_short(short_unit);
        }
        if (has(flag::short_skew)) {
            m_matrix[b] = take_short(short_unit);
            m_matrix[c] = take_short(short_unit);
        }
    }

    ByteView m_tag;
    const Strings* m_strings;
    std::uint32_t m_flags;
    std::size_t m_at;
    afp_math::Matrix m_matrix = afp_math::identity;
    Placement m_placement;
};

class MovieReader {
public:
    explicit MovieReader(ByteView file) : m_file(file), m_strings(file) {}

    Movie run()
    {
        m_movie.name = m_strings.at(m_file.u16(header::name));
        const auto half_between = [&](std::size_t first, std::size_t last) {
            return static_cast<float>(m_file.u16(last) - m_file.u16(first)) * units::half;
        };
        m_movie.middle
            = {.x = half_between(header::left, header::right), .y = half_between(header::top, header::bottom)};
        m_movie.root = read_clip(m_file.from(m_file.u32(header::root)));
        return std::move(m_movie);
    }

private:
    Clip read_clip(ByteView data)
    {
        Clip clip;
        read_labels(data, clip);
        const std::vector<std::optional<Step>> steps = read_tags(data);
        for (std::size_t frame = 0; frame < data.u32(container::frame_count); ++frame) {
            const std::uint32_t entry = data.u32(data.u32(container::frames) + frame * container::frame_size);
            clip.frames.push_back(frame_steps(steps, entry));
        }
        return clip;
    }

    void read_labels(ByteView data, Clip& clip) const
    {
        const bool script_labels = (data.u16(0) & container::has_script_labels) != 0;
        const std::size_t label_count = data.u16(container::label_count)
            + (script_labels ? std::size_t{data.u32(container::script_label_count)} : 0);
        for (std::size_t label = 0; label < label_count; ++label) {
            const std::size_t at = data.u32(container::labels) + label * container::label_size;
            clip.labels.emplace(m_strings.at(data.u16(at + word_bytes)), data.u16(at));
        }
    }

    [[nodiscard]] static std::vector<Step> frame_steps(
        const std::vector<std::optional<Step>>& steps, std::uint32_t entry)
    {
        std::vector<Step> result;
        const std::size_t first = entry & container::first_tag_mask;
        const std::size_t last = first + (entry >> container::frame_count_shift);
        for (std::size_t index = first; index < last; ++index) {
            if (steps.at(index)) {
                result.push_back(*steps[index]);
            }
        }
        return result;
    }

    std::vector<std::optional<Step>> read_tags(ByteView data)
    {
        std::vector<std::optional<Step>> steps;
        std::size_t at = data.u32(container::tags);
        for (std::uint32_t index = 0; index < data.u32(container::tag_count); ++index) {
            const std::uint32_t entry = data.u32(at);
            const std::size_t size = entry & tag::size_mask;
            steps.push_back(read_tag(entry >> tag::code_shift, data.part(at + tag::header_size, size)));
            at += tag::header_size + size;
        }
        return steps;
    }

    std::optional<Step> read_tag(unsigned code, ByteView data)
    {
        switch (code) {
        case tag::sprite:
            m_movie.sprites.emplace(data.u16(tag::id), read_clip(data.from(tag::sprite_container)));
            return std::nullopt;
        case tag::shape:
            m_movie.shapes.push_back(data.u16(tag::id));
            return std::nullopt;
        case tag::image:
            m_movie.images.emplace(data.u16(tag::image_id), m_strings.at(data.u16(tag::image_name)));
            return std::nullopt;
        case tag::place:
            return PlacementReader(data, m_strings).run();
        case tag::remove:
            return Removal{.depth = data.u16(tag::id)};
        case tag::action:
            return read_commands(data, m_strings);
        default:
            return std::nullopt;
        }
    }

    ByteView m_file;
    Strings m_strings;
    Movie m_movie;
};

}

Movie read_movie(std::span<const std::uint8_t> file)
{
    const ByteView view(file);
    if ((view.u32(0) & magic_mask) != (magic & magic_mask)) {
        throw BadData("not a movie");
    }
    return MovieReader(view).run();
}

}
