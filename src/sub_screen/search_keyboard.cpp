#include "sub_screen/search_keyboard.h"

#include "core/units.h"

#include <format>

namespace dilemma::sub_screen {

namespace {

constexpr const char* group_path = "keyboard_group_usr";
constexpr const char* kana_path = "keyboard_group_usr/keyboard_ja_usr";
constexpr const char* latin_path = "keyboard_group_usr/keyboard_en_usr";
constexpr const char* hide_path = "keyboard_group_usr/key_storage_usr";
constexpr const char* input_path = "keyboard_group_usr/searchbox_input_usr";
constexpr const char* found_path = "keyboard_group_usr/hitcount_usr";
constexpr const char* cursor_path = "keyboard_group_usr/cursor_usr";

constexpr afp_math::Channels invisible{1.0F, 1.0F, 1.0F, 0.0F};
constexpr TextStyle word_style{.face = Face::words, .size = 39};
constexpr float input_width = 600.0F;
constexpr float found_width = 300.0F;
constexpr float cursor_gap = 3.0F;
constexpr float bar_below_hide_button = 23.0F;

}

SearchKeyboard::SearchKeyboard(AssetLibrary& assets)
    : m_layer(assets.required_animation("keyboard_all"), Entrance::played),
      m_boards{Board{.path = kana_path}, Board{.path = latin_path}}, m_hide(hide_path), m_input(input_path)
{
    const std::array plans{kana_keys(), latin_keys()};
    for (std::size_t board = 0; board < m_boards.size(); ++board) {
        for (const KeyPlan& plan : plans[board]) {
            m_boards[board].keys.push_back(
                {.plan = plan, .button = TouchButton(std::format("{}/key_{}_usr", m_boards[board].path, plan.name))});
        }
    }
    m_hide.set_lit_when_held(false);
    m_input.set_lit_when_held(false);
}

void SearchKeyboard::open()
{
    if (m_layer.wanted()) {
        return;
    }
    m_layer.open();
    m_typed.clear();
    m_changed = false;
    m_hidden = false;
    for (Board& board : m_boards) {
        for (Key& key : board.keys) {
            key.button.reset();
        }
    }
    m_hide.reset();
    m_input.reset();
    for (const char* path : {input_path, found_path}) {
        if (MovieClip* clip = m_layer.clip().find(path)) {
            clip->set_color(invisible);
        }
    }
    show_board();
}

void SearchKeyboard::show_board()
{
    for (std::size_t board = 0; board < m_boards.size(); ++board) {
        if (MovieClip* clip = m_layer.clip().find(m_boards[board].path)) {
            clip->show(board == m_board);
        }
    }
}

void SearchKeyboard::press(const KeyPlan& plan, Requests& requests)
{
    const bool changed = m_typed.press(plan);
    m_changed = m_changed || changed;
    if (plan.action == KeyAction::switch_board) {
        m_board = (m_board + 1) % m_boards.size();
        show_board();
    }
    const bool typing = plan.action == KeyAction::type || plan.action == KeyAction::space;
    if (plan.action == KeyAction::erase) {
        if (changed) {
            requests.emplace_back(Cue::erase);
        }
    } else if (changed || !typing) {
        requests.emplace_back(Cue::key);
    }
}

void SearchKeyboard::update_keys(Contacts contacts, Requests& requests)
{
    const std::size_t board = m_board;
    for (Key& key : m_boards.at(board).keys) {
        key.button.update(m_layer.clip(), contacts);
        if (key.button.clicked()) {
            press(key.plan, requests);
        }
    }
}

void SearchKeyboard::update_hiding(Contacts contacts, Requests& requests)
{
    MovieClip& clip = m_layer.clip();
    m_hide.update(clip, contacts);
    m_input.update(clip, contacts);
    MovieClip* group = clip.find(group_path);
    if (group == nullptr || (!m_hide.clicked() && !(m_hidden && m_input.clicked()))) {
        return;
    }
    if (m_hidden && group->stands_between("hide_loop", "hide_to_disp")) {
        m_hidden = false;
        group->go_to_and_play("hide_to_disp");
        requests.emplace_back(Cue::pad_open);
    } else if (!m_hidden && group->stands_between("disp_loop", "disp_to_hide")) {
        m_hidden = true;
        group->go_to_and_play("disp_to_hide");
        requests.emplace_back(Cue::close);
    }
}

void SearchKeyboard::update(Contacts contacts, Requests& requests)
{
    m_changed = false;
    if (m_layer.ready()) {
        if (!m_hidden) {
            update_keys(contacts, requests);
        }
        update_hiding(contacts, requests);
    }
    m_layer.update();
}

std::optional<Box> SearchKeyboard::hide_button()
{
    const MovieClip* clip = m_layer.clip().find(hide_path);
    return clip == nullptr ? std::nullopt : clip->world_bounds();
}

bool SearchKeyboard::covers(const Point& point)
{
    const std::optional<Box> button = hide_button();
    return button && (contains(touch_box(button), point) || point.y > button->top + bar_below_hide_button);
}

void SearchKeyboard::draw(DrawList& list, TextSource& texts, std::size_t songs_found)
{
    if (m_layer.closed()) {
        return;
    }
    MovieClip& clip = m_layer.clip();
    const MovieClip* input = clip.find(input_path);
    const MovieClip* found = clip.find(found_path);
    MovieClip* cursor = clip.find(cursor_path);
    const MovieClip* group = clip.find(group_path);
    if (input == nullptr || found == nullptr || cursor == nullptr || group == nullptr) {
        return;
    }
    const Text typed = texts.text(word_style, m_typed.shown());
    const Point words = input->position();
    const float words_left = words.x - input_width * units::half;
    cursor->set_position({.x = words_left + width_of(typed) + cursor_gap, .y = words.y});
    m_layer.draw(list);
    const afp_math::Channels color = group->world_color();
    const Point input_at = input->world_position();
    const Point found_at = found->world_position();
    draw_text(list, typed,
        {.at = {.x = input_at.x - input_width * units::half, .y = input_at.y}, .align = Align::left, .color = color});
    draw_text(list, texts.text(word_style, std::format(L"{} 件", songs_found)),
        {.at = {.x = found_at.x + found_width * units::half, .y = found_at.y}, .align = Align::right, .color = color});
}

}
