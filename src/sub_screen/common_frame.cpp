#include "sub_screen/common_frame.h"

#include "core/units.h"
#include "sub_screen/screen_rate.h"
#include "sub_screen/timer_digits.h"

#include <algorithm>
#include <format>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr int slot_count = 5;
constexpr float current_brightness = 0.5F;
constexpr float brightness_step = 0.5F / (static_cast<float>(updates_per_second) / 4.0F);
constexpr int timer_fade_updates = 60;
constexpr int most_seconds = 99;
constexpr const char* timer_path = "timer__usr";
constexpr const char* premium_timer_path = "timer_premium_usr";

constexpr std::array<const char*, 4> tab_animations{"tab_home", "tab_option", "tab_search", "tab_result"};

afp_math::Channels grey(float brightness)
{
    return {brightness, brightness, brightness, 1.0F};
}

afp_math::Channels see_through(float part)
{
    return {1.0F, 1.0F, 1.0F, part};
}

}

CommonFrame::CommonFrame(AssetLibrary& assets)
    : m_assets(&assets), m_layer(assets.required_animation("common_frame"), Entrance::faded)
{
}

void CommonFrame::open(std::span<const Tab> tabs, Tab current)
{
    m_layer.open();
    m_current = current;
    m_pad.reset();
    fill_slots(tabs);
    for (const char* path : {timer_path, premium_timer_path}) {
        if (MovieClip* timer = m_layer.clip().find(path)) {
            timer->go_to_and_stop("stop_timer");
            timer->set_color(see_through(0.0F));
        }
    }
}

void CommonFrame::fill_slots(std::span<const Tab> tabs)
{
    m_tabs.clear();
    for (int slot = 0; slot < slot_count; ++slot) {
        MovieClip& clip = m_layer.clip();
        MovieClip* place = clip.find(std::format("tab_{:02}_usr", slot + 1));
        MovieClip* notice = clip.find(std::format("notis_{:02}_usr", slot + 1));
        if (place == nullptr || notice == nullptr) {
            continue;
        }
        const bool used = std::cmp_less(slot, tabs.size());
        place->show(used);
        notice->show(false);
        if (used) {
            const Tab tab = tabs[static_cast<std::size_t>(slot)];
            place->load(m_assets->required_animation(tab_animations[static_cast<std::size_t>(tab)]));
            m_tabs.push_back({.tab = tab,
                .button = TouchButton(std::format("tab_{:02}_usr", slot + 1)),
                .brightness = tab == m_current ? current_brightness : 1.0F});
            place->set_color(grey(m_tabs.back().brightness));
        }
    }
}

void CommonFrame::set_current(Tab current)
{
    if (current == m_current) {
        return;
    }
    m_current = current;
    for (TabButton& tab : m_tabs) {
        if (tab.tab == current) {
            tab.button.let_go(m_layer.clip());
        }
    }
}

FrameTouches CommonFrame::update(Contacts contacts, std::optional<int> seconds_left)
{
    FrameTouches touches;
    if (m_layer.closed()) {
        return touches;
    }
    if (m_layer.wanted()) {
        update_tabs(contacts, touches);
        m_pad.update(m_layer.clip(), contacts);
        touches.pad = m_pad.clicked();
    }
    update_timer(seconds_left);
    m_layer.update();
    return touches;
}

void CommonFrame::update_tabs(Contacts contacts, FrameTouches& touches)
{
    for (TabButton& tab : m_tabs) {
        const bool current = tab.tab == m_current;
        if (!current) {
            tab.button.update(m_layer.clip(), contacts);
        }
        if (!current && tab.button.clicked()) {
            touches.tab = tab.tab;
        }
        tab.brightness
            = std::clamp(tab.brightness + (current ? -brightness_step : brightness_step), current_brightness, 1.0F);
        if (MovieClip* clip = m_layer.clip().find(tab.button.path())) {
            clip->set_color(grey(tab.brightness));
        }
    }
}

void CommonFrame::update_timer(std::optional<int> seconds_left)
{
    m_timer_shown = std::clamp(m_timer_shown + (seconds_left ? 1 : -1), 0, timer_fade_updates);
    m_seconds_left = std::clamp(seconds_left.value_or(m_seconds_left), 0, most_seconds);
    MovieClip* timer = m_layer.clip().find(timer_path);
    if (timer == nullptr) {
        return;
    }
    timer->set_color(see_through(static_cast<float>(m_timer_shown) / static_cast<float>(timer_fade_updates)));
    show_digit("timer__usr/timer_10_usr", timer_digits::tens_image(m_seconds_left / units::decimal_base));
    show_digit("timer__usr/timer_01_usr", timer_digits::ones_image(m_seconds_left % units::decimal_base));
}

void CommonFrame::show_digit(const char* path, const std::string& image)
{
    MovieClip* clip = m_layer.clip().find(path);
    if (clip != nullptr) {
        clip->set_pictures(m_assets->image(image));
    }
}

}
