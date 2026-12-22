#include "core/release_page.h"

#include <algorithm>
#include <format>
#include <utility>

namespace dilemma::release_page {

namespace {

constexpr int first_release_y = 176;
constexpr int title_height = 26;
constexpr int line_height = 22;
constexpr int release_gap = 20;
constexpr int notes_x = 46;
constexpr int note_indent = 20;
constexpr int closing_line_glyphs = 26;

struct Room {
    int y = 0;
    int bottom_y = 0;
    int glyphs = 0;

    [[nodiscard]] bool left() const { return y + release_gap <= bottom_y && glyphs >= 0; }
};

using Row = std::vector<Text>;

int glyphs_of(const Row& row)
{
    int glyphs = 0;
    for (const Text& text : row) {
        glyphs += static_cast<int>(std::ranges::count_if(text.characters, [](char c) { return c != ' '; }));
    }
    return glyphs;
}

std::size_t length_within(const std::string& text, int width, const CharacterWidths& widths)
{
    std::size_t length = 0;
    int used = 0;
    while (length < text.size()) {
        used += width_of(text.substr(length, 1), widths);
        if (used > width) {
            break;
        }
        ++length;
    }
    return std::max<std::size_t>(length, 1);
}

std::vector<std::string> wrapped(std::string text, int width, const CharacterWidths& widths)
{
    std::vector<std::string> lines;
    while (width_of(text, widths) > width) {
        const std::size_t length = length_within(text, width, widths);
        const std::size_t space = text.rfind(' ', length);
        const bool between_words = space != std::string::npos && space > 0;
        lines.push_back(text.substr(0, between_words ? space : length));
        text.erase(0, between_words ? space + 1 : length);
    }
    lines.push_back(std::move(text));
    return lines;
}

void add_note_rows(std::vector<Row>& rows, const NoteLine& note, const Fit& fit)
{
    const int note_x = notes_x + note.depth * note_indent;
    const int text_x = note.bullet ? note_x + note_indent : note_x;
    bool bullet = note.bullet;
    for (std::string& line : wrapped(note.text, fit.area.right_x - text_x, fit.widths)) {
        Row row;
        if (std::exchange(bullet, false)) {
            row.push_back({.x = note_x, .characters = "-"});
        }
        row.push_back({.x = text_x, .characters = std::move(line)});
        rows.push_back(std::move(row));
    }
}

Row title_row(const Release& release, const Fit& fit)
{
    const ReleaseVersion& version = release.version;
    return {
        {.x = left_x,
            .tone = Tone::cyan,
            .characters = std::format("{}.{}.{}", version.major, version.minor, version.patch)},
        right_aligned({.tone = Tone::grey, .characters = release.date}, fit.area.right_x, fit.widths),
    };
}

std::size_t fitting_rows(std::span<const Row> rows, Room room)
{
    std::size_t fitting = 0;
    for (const Row& row : rows) {
        room.y += line_height;
        room.glyphs -= glyphs_of(row);
        if (!room.left()) {
            break;
        }
        ++fitting;
    }
    return fitting;
}

class Page {
public:
    explicit Page(const Fit& fit)
        : m_fit(fit),
          m_room{.y = first_release_y, .bottom_y = fit.area.bottom_y, .glyphs = fit.glyphs - closing_line_glyphs}
    {
    }

    [[nodiscard]] bool add_whole(const Release& release)
    {
        const std::vector<Row> rows = rows_of(release);
        const Room below_title = room_below_title(rows.front());
        const std::span<const Row> notes = std::span(rows).subspan(1);
        if (!below_title.left() || fitting_rows(notes, below_title) < notes.size()) {
            return false;
        }
        place(rows);
        return true;
    }

    void add_cut(const Release& release)
    {
        std::vector<Row> rows = rows_of(release);
        const std::span<const Row> notes = std::span(rows).subspan(1);
        rows.resize(1 + fitting_rows(notes, room_below_title(rows.front())));
        place(rows);
    }

    void close(std::string text)
    {
        m_texts.push_back({.x = left_x, .y = m_room.y, .tone = Tone::grey, .characters = std::move(text)});
    }

    [[nodiscard]] std::vector<Text> texts() && { return std::move(m_texts); }

private:
    [[nodiscard]] std::vector<Row> rows_of(const Release& release) const
    {
        std::vector<Row> rows{title_row(release, m_fit)};
        for (const NoteLine& note : release.notes) {
            add_note_rows(rows, note, m_fit);
        }
        return rows;
    }

    [[nodiscard]] Room room_below_title(const Row& title) const
    {
        return {.y = m_room.y + title_height, .bottom_y = m_room.bottom_y, .glyphs = m_room.glyphs - glyphs_of(title)};
    }

    void place(std::span<const Row> rows)
    {
        int height = title_height;
        for (const Row& row : rows) {
            for (Text text : row) {
                text.y = m_room.y;
                m_texts.push_back(std::move(text));
            }
            m_room.y += std::exchange(height, line_height);
            m_room.glyphs -= glyphs_of(row);
        }
        m_room.y += release_gap;
    }

    Fit m_fit;
    Room m_room;
    std::vector<Text> m_texts;
};

}

int width_of(const std::string& text, const CharacterWidths& widths)
{
    int width = 0;
    for (const char character : text) {
        const auto index = static_cast<unsigned char>(character);
        width += index < widths.size() ? widths[index] : 0;
    }
    return width;
}

Text right_aligned(Text text, int right_x, const CharacterWidths& widths)
{
    text.x = right_x - width_of(text.characters, widths);
    return text;
}

std::string release_count(std::size_t releases)
{
    return std::format("{} NEW RELEASE{}", releases, releases == 1 ? "" : "S");
}

std::vector<Text> release_list(std::span<const Release> releases, const Fit& fit)
{
    Page page(fit);
    for (std::size_t i = 0; i < releases.size(); ++i) {
        if (page.add_whole(releases[i])) {
            continue;
        }
        if (i == 0) {
            page.add_cut(releases[i]);
            page.close("MORE ON GITHUB");
        } else {
            const std::size_t older = releases.size() - i;
            page.close(std::format("AND {} OLDER RELEASE{} ON GITHUB", older, older == 1 ? "" : "S"));
        }
        break;
    }
    return std::move(page).texts();
}

}
