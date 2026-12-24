#include "sub_screen/setting_menu.h"

#include <algorithm>
#include <format>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr const char* opening_label = "hide_to_disp";
constexpr const char* open_label = "disp_loop";
constexpr const char* closing_label = "disp_to_hide";

float part_between(int frame, int first, int last)
{
    return std::clamp(static_cast<float>(frame - first) / static_cast<float>(last - first), 0.0F, 1.0F);
}

}

SettingMenu::SettingMenu(const MenuPlan& plan) : m_plan(plan)
{
    for (const MenuEntry& entry : plan.entries) {
        m_buttons.emplace_back(entry.clip).set_lit_when_held(false);
    }
}

void SettingMenu::start(MovieClip& page, AssetLibrary& assets, int chosen)
{
    MovieClip* menu = page.find(m_plan.path);
    if (menu == nullptr) {
        return;
    }
    menu->go_to_and_play("hide_loop");
    m_phase = Phase::closed;
    m_chosen = chosen;
    for (std::size_t index = 0; index < m_buttons.size(); ++index) {
        m_buttons[index].reset();
        if (MovieClip* entry = menu->find(m_plan.entries[index].clip)) {
            entry->load(assets.required_animation(m_plan.entries[index].animation));
            entry->go_to_and_play(std::cmp_equal(index, chosen) ? "select" : "no_select");
        }
    }
    fade_entries(*menu, 0.0F);
}

void SettingMenu::show_chosen(MovieClip& page, int chosen)
{
    MovieClip* menu = page.find(m_plan.path);
    if (menu == nullptr || chosen == m_chosen) {
        return;
    }
    const auto play = [&](int index, const char* label) {
        if (index < 0 || std::cmp_greater_equal(index, m_plan.entries.size())) {
            return;
        }
        if (MovieClip* entry = menu->find(m_plan.entries[static_cast<std::size_t>(index)].clip)) {
            entry->go_to_and_play(label);
        }
    };
    play(m_chosen, "no_select");
    play(chosen, "select");
    m_chosen = chosen;
    if (m_phase == Phase::closed) {
        fade_entries(*menu, 0.0F);
    }
}

void SettingMenu::fade_entries(MovieClip& menu, float part) const
{
    for (std::size_t index = 0; index < m_buttons.size(); ++index) {
        if (MovieClip* entry = menu.find(m_plan.entries[index].clip)) {
            entry->set_color({1.0F, 1.0F, 1.0F, std::cmp_equal(index, m_chosen) ? 1.0F : part});
        }
    }
}

bool SettingMenu::covers(MovieClip& page, Contacts contacts) const
{
    const MovieClip* panel = page.find(std::format("{}/panel_usr", m_plan.path));
    const std::optional<Box> shape = touch_box(panel == nullptr ? std::nullopt : panel->world_bounds());
    return std::ranges::any_of(contacts, [&](const Contact& contact) { return contains(shape, contact.at); });
}

std::optional<int> SettingMenu::clicked_entry() const
{
    const auto found = std::ranges::find_if(m_buttons, &TouchButton::clicked);
    return found == m_buttons.end() ? std::nullopt : std::optional(static_cast<int>(found - m_buttons.begin()));
}

void SettingMenu::start_opening(MovieClip& menu)
{
    menu.go_to_and_play(opening_label);
    m_phase = Phase::opening;
}

void SettingMenu::start_closing(MovieClip& menu)
{
    menu.go_to_and_play(closing_label);
    m_phase = Phase::closing;
}

void SettingMenu::move(MovieClip& menu)
{
    if (m_phase == Phase::opening) {
        const int frame = menu.frame();
        const int last = menu.label_frame(open_label).value_or(0);
        fade_entries(menu, part_between(frame, menu.label_frame(opening_label).value_or(0), last));
        if (frame >= last) {
            m_phase = Phase::ready;
        }
    } else if (m_phase == Phase::closing) {
        fade_entries(menu, 0.0F);
        m_phase = Phase::closed;
    }
}

std::optional<int> SettingMenu::update(MovieClip& page, Contacts contacts, bool takes_touches)
{
    MovieClip* menu = page.find(m_plan.path);
    if (menu == nullptr) {
        return std::nullopt;
    }
    move(*menu);
    for (TouchButton& button : m_buttons) {
        button.update(*menu, takes_touches ? contacts : Contacts{});
    }
    const std::optional<int> clicked = clicked_entry();
    if (m_phase == Phase::closed && clicked) {
        start_opening(*menu);
        return m_chosen;
    }
    if (m_phase != Phase::ready) {
        return std::nullopt;
    }
    const bool touched_elsewhere = std::ranges::any_of(contacts, &Contact::began) && !covers(page, contacts);
    if (clicked || touched_elsewhere) {
        start_closing(*menu);
    }
    return clicked;
}

}
