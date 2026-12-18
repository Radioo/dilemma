#include "core/release_notes.h"

#include <windows.h>

#include <md4c.h>

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace dilemma {

namespace {

constexpr UINT us_ascii = 20127;
constexpr std::string_view generated_link = "Full Changelog: ";

struct Entity {
    std::string_view name;
    char character;
};

constexpr std::array<Entity, 4> entities{{
    {"&amp;", '&'},
    {"&lt;", '<'},
    {"&gt;", '>'},
    {"&quot;", '"'},
}};

std::wstring wide_from_utf8(std::string_view text)
{
    const int size = static_cast<int>(text.size());
    std::wstring wide(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), size, nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), size, wide.data(), static_cast<int>(wide.size()));
    return wide;
}

std::string ascii_from_utf8(std::string_view text)
{
    const std::wstring wide = wide_from_utf8(text);
    const int size = static_cast<int>(wide.size());
    const int needed = WideCharToMultiByte(us_ascii, 0, wide.data(), size, nullptr, 0, nullptr, nullptr);
    std::string ascii(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(us_ascii, 0, wide.data(), size, ascii.data(), needed, nullptr, nullptr);
    std::ranges::replace_if(ascii, [](char c) { return c < ' '; }, ' ');
    return ascii;
}

class LineBuilder {
public:
    void enter(MD_BLOCKTYPE type)
    {
        finish_line();
        if (is_list(type)) {
            ++m_lists;
        }
        m_bullet = m_bullet || type == MD_BLOCK_LI;
    }

    void leave(MD_BLOCKTYPE type)
    {
        finish_line();
        if (is_list(type)) {
            --m_lists;
        }
        m_bullet = m_bullet && type != MD_BLOCK_LI;
    }

    void text(MD_TEXTTYPE type, std::string_view characters)
    {
        switch (type) {
        case MD_TEXT_HTML:
            break;
        case MD_TEXT_BR:
        case MD_TEXT_SOFTBR:
            finish_line();
            break;
        case MD_TEXT_ENTITY:
            add_entity(characters);
            break;
        case MD_TEXT_CODE:
            add_code(characters);
            break;
        default:
            m_text += characters;
        }
    }

    [[nodiscard]] std::vector<NoteLine> lines() && { return std::move(m_lines); }

private:
    static bool is_list(MD_BLOCKTYPE type) { return type == MD_BLOCK_UL || type == MD_BLOCK_OL; }

    void add_entity(std::string_view characters)
    {
        const auto entity = std::ranges::find(entities, characters, &Entity::name);
        if (entity == entities.end()) {
            m_text += characters;
        } else {
            m_text += entity->character;
        }
    }

    void add_code(std::string_view characters)
    {
        for (const char character : characters) {
            if (character == '\n') {
                finish_line();
            } else {
                m_text += character;
            }
        }
    }

    void finish_line()
    {
        const std::string text = ascii_from_utf8(std::exchange(m_text, {}));
        if (text.empty() || text.starts_with(generated_link)) {
            return;
        }
        const bool bullet = std::exchange(m_bullet, false);
        m_lines.push_back({.depth = bullet ? m_lists - 1 : m_lists, .bullet = bullet, .text = text});
    }

    std::vector<NoteLine> m_lines;
    std::string m_text;
    int m_lists = 0;
    bool m_bullet = false;
};

LineBuilder& builder(void* user)
{
    return *static_cast<LineBuilder*>(user);
}

int enter_block(MD_BLOCKTYPE type, void*, void* user)
{
    builder(user).enter(type);
    return 0;
}

int leave_block(MD_BLOCKTYPE type, void*, void* user)
{
    builder(user).leave(type);
    return 0;
}

int ignore_span(MD_SPANTYPE, void*, void*)
{
    return 0;
}

int add_text(MD_TEXTTYPE type, const MD_CHAR* characters, MD_SIZE size, void* user)
{
    builder(user).text(type, {characters, size});
    return 0;
}

}

std::vector<NoteLine> plain_note_lines(const std::string& markdown)
{
    const MD_PARSER parser{
        .flags = MD_FLAG_STRIKETHROUGH,
        .enter_block = enter_block,
        .leave_block = leave_block,
        .enter_span = ignore_span,
        .leave_span = ignore_span,
        .text = add_text,
    };
    LineBuilder lines;
    md_parse(markdown.data(), static_cast<MD_SIZE>(markdown.size()), &parser, &lines);
    return std::move(lines).lines();
}

}
