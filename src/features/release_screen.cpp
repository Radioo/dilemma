#include "features/release_screen.h"

#include "dilemma_version.h"
#include "features/game_text.h"
#include "features/release_check.h"
#include "hook/game_module.h"
#include "hook/stack_values.h"

#include <windows.h>

#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::release_screen {

namespace {

using game_text::Color;
using game_text::PrintColored;
using release_page::CharacterWidths;
using release_page::Text;
using release_page::Tone;
using StartPressed = bool(__cdecl*)();

constexpr int status_y = 130;
constexpr std::uint64_t ms_per_second = 1000;
constexpr std::uint64_t longest_stay_ms = 30 * ms_per_second;
constexpr std::uint8_t screen_font = 1;
constexpr int glyphs_for_other_texts = 200;

constexpr Color yellow{1.0F, 1.0F, 0.0F, 1.0F};
constexpr Color green{0.0F, 1.0F, 0.0F, 1.0F};
constexpr Color grey{0.6F, 0.6F, 0.6F, 1.0F};

constexpr bool wide_pointers = sizeof(void*) == sizeof(std::uint64_t);
constexpr Field<std::int32_t> displayed_glyphs_limit{wide_pointers ? 0x10 : 0x8};
constexpr Records glyph_table{
    .first{wide_pointers ? 0x11C0 : 0x11A4}, .count{wide_pointers ? 0x11C8 : 0x11A8}, .stride = 40};
constexpr Field<std::uint8_t> glyph_font{0x0};
constexpr Field<std::uint8_t> glyph_used{0x1};
constexpr Field<std::int32_t> glyph_advance{0x1C};
constexpr Field<std::uint16_t> glyph_character{0x24};

PrintColored g_print_colored = nullptr;
StartPressed g_start_pressed = nullptr;
std::uintptr_t g_text_engine = 0;
std::uintptr_t g_stay = 0;
release_page::Area g_area{};
int g_footer_y = 0;
safetyhook::MidHook g_texts_start;
safetyhook::MidHook g_leave;

std::optional<std::vector<Text>> g_list;
std::optional<std::uint64_t> g_held_since;
bool g_left = false;

const Color& color_of(Tone tone)
{
    switch (tone) {
    case Tone::cyan:
        return game_text::cyan;
    case Tone::yellow:
        return yellow;
    case Tone::green:
        return green;
    case Tone::grey:
        return grey;
    case Tone::white:
        break;
    }
    return game_text::white;
}

std::string with_escaped_markup(const std::string& text)
{
    std::string escaped;
    for (const char character : text) {
        escaped.append(character == '<' ? 2 : 1, character);
    }
    return escaped;
}

void print(const Text& text)
{
    g_print_colored(text.x, text.y, &color_of(text.tone), "%s", with_escaped_markup(text.characters).c_str());
}

CharacterWidths read_character_widths()
{
    CharacterWidths widths{};
    glyph_table.for_each(g_text_engine, [&widths](std::uintptr_t glyph) {
        const std::uint16_t character = glyph_character.get(glyph);
        if (glyph_used.get(glyph) != 0 && glyph_font.get(glyph) == screen_font && character < widths.size()) {
            widths[character] = glyph_advance.get(glyph);
        }
    });
    return widths;
}

const CharacterWidths& character_widths()
{
    static const CharacterWidths widths = read_character_widths();
    return widths;
}

Text check_status()
{
    const std::size_t releases = release_check::found_releases().size();
    if (releases > 0) {
        return {.tone = Tone::yellow, .characters = release_page::release_count(releases)};
    }
    switch (release_check::state()) {
    case release_check::State::finished:
        return {.tone = Tone::green, .characters = "UP TO DATE"};
    case release_check::State::failed:
        return {.tone = Tone::grey, .characters = "NO CONNECTION TO GITHUB"};
    case release_check::State::checking:
        break;
    }
    return {.tone = Tone::yellow, .characters = "CHECKING.."};
}

void print_right(Text text, int y)
{
    text.y = y;
    print(release_page::right_aligned(std::move(text), g_area.right_x, character_widths()));
}

void print_status()
{
    const std::string name = "DILEMMA ";
    const int version_x = release_page::left_x + release_page::width_of(name, character_widths());
    print({.x = release_page::left_x, .y = status_y, .characters = name});
    print({.x = version_x, .y = status_y, .tone = Tone::cyan, .characters = std::string(version)});
    print_right(check_status(), status_y);
}

void print_releases()
{
    if (!g_list) {
        const int glyphs = displayed_glyphs_limit.get(g_text_engine) - glyphs_for_other_texts;
        g_list = release_page::release_list(
            release_check::found_releases(), {.widths = character_widths(), .glyphs = glyphs, .area = g_area});
    }
    for (const Text& text : *g_list) {
        print(text);
    }
    print({.x = release_page::left_x,
        .y = g_footer_y,
        .tone = Tone::cyan,
        .characters = "github.com/Radioo/dilemma/releases"});
}

std::uint64_t stay_left_ms(std::uint64_t held_since)
{
    const std::uint64_t held = GetTickCount64() - held_since;
    return held < longest_stay_ms ? longest_stay_ms - held : 0;
}

void on_texts_start(safetyhook::Context&)
{
    print_status();
    if (release_check::found_releases().empty()) {
        return;
    }
    print_releases();
    if (g_held_since) {
        const std::uint64_t seconds = (stay_left_ms(*g_held_since) + ms_per_second - 1) / ms_per_second;
        print_right({.characters = std::format("START : CONTINUE ({})", seconds)}, g_footer_y);
    }
}

void on_leave(safetyhook::Context& context)
{
    if (g_left || release_check::found_releases().empty()) {
        return;
    }
    if (!g_held_since) {
        g_held_since = GetTickCount64();
    }
    g_left = g_start_pressed() || stay_left_ms(*g_held_since) == 0;
    if (!g_left) {
        game::continue_at(context, g_stay);
    }
}

}

bool install(const Layout& layout)
{
    if (!game::matches(layout.texts_start) || !game::matches(layout.leave) || !game::matches(layout.print_colored)) {
        return false;
    }
    g_print_colored = function_at<PrintColored>(game::address(layout.print_colored.rva));
    g_start_pressed = function_at<StartPressed>(game::address(layout.start_pressed));
    g_text_engine = game::address(layout.text_engine);
    g_stay = game::address(layout.stay);
    g_area = layout.area;
    g_footer_y = layout.footer_y;
    g_texts_start = game::mid_hook_at(layout.texts_start, on_texts_start);
    g_leave = game::mid_hook_at(layout.leave, on_leave);
    if (!g_texts_start || !g_leave) {
        return false;
    }
    release_check::start();
    return true;
}

}
