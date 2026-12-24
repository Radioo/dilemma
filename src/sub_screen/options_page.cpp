#include "sub_screen/options_page.h"

#include "core/units.h"
#include "sub_screen/screen_rate.h"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <span>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::array place_entries{
    MenuEntry{.clip = "upper_plus_usr", .animation = "upper_plus"},
    MenuEntry{.clip = "upper_usr", .animation = "upper"},
    MenuEntry{.clip = "standard_usr", .animation = "standard"},
    MenuEntry{.clip = "lower_usr", .animation = "lower"},
    MenuEntry{.clip = "off_position_usr", .animation = "option_off"},
};
constexpr std::array millisecond_entries{
    MenuEntry{.clip = "early_late_all_usr", .animation = "early_late_all"},
    MenuEntry{.clip = "early_late_critical_usr", .animation = "early_late_critical"},
    MenuEntry{.clip = "early_late_near_usr", .animation = "early_late_near"},
    MenuEntry{.clip = "early_late_off_usr", .animation = "early_late_off"},
};
constexpr std::array kind_entries{
    MenuEntry{.clip = "early_late_critical_usr", .animation = "early_late_critical"},
    MenuEntry{.clip = "early_late_near_usr", .animation = "early_late_near"},
    MenuEntry{.clip = "early_late_off_usr", .animation = "early_late_off"},
};

constexpr std::array menu_plans{
    MenuPlan{.setting = Setting::judgement_place,
        .path = "option_early_late_position_base_usr/option_early_late_position_usr",
        .entries = place_entries},
    MenuPlan{.setting = Setting::judgement_milliseconds,
        .path = "option_plusminus_ms_style_base_usr/option_plusminus_ms_style_usr",
        .entries = millisecond_entries},
    MenuPlan{.setting = Setting::judgement_kinds,
        .path = "option_early_late_style_base_usr/option_early_late_style_usr",
        .entries = kind_entries},
};

constexpr std::array slider_plans{
    SliderPlan{.setting = Setting::sound_offset,
        .group = "judge_sound_all_usr",
        .slider = "judge_sound_slider_usr",
        .raise = "judge_sound_arrow_plus_usr",
        .lower = "judge_sound_arrow_minus_usr",
        .number = "judge_sound_usr"},
    SliderPlan{.setting = Setting::picture_offset,
        .group = "judge_draw_all_usr",
        .slider = "judge_draw_slider_usr",
        .raise = "judge_draw_arrow_plus_usr",
        .lower = "judge_draw_arrow_minus_usr",
        .number = "judge_draw_usr"},
    SliderPlan{.setting = Setting::lane_speed,
        .group = "lanespeed_all_usr",
        .slider = "lanespeed_slider_usr",
        .raise = "hispeed_arrow_plus_usr",
        .lower = "hispeed_arrow_minus_usr",
        .number = "lanespeed_usr"},
};

constexpr const char* swap_group = "option_early_late_color_base_usr/option_early_late_color_usr";
constexpr const char* headphone_number = "option_headphone_volume_usr/headphone_volume_num_usr";

constexpr std::array unused_clips{
    "option_usr",
    "option_lighting_usr",
    "option_bg_base_usr",
    "option_mirror_base_usr",
    "option_panel_ratestyle_base_usr",
    "option_linecolor_base_usr",
    "option_s_critical_base_usr",
    "option_systemvoice_base_usr",
    "option_valkyrie_base_usr",
    "option_rank_base_usr",
    "option_score_style_base_usr",
    "option_challenge_base_usr",
    "option_target_base_usr",
    "option_konasute_base_usr",
    "option_avg_base_usr",
    "lane_preview_base_usr",
    "lanespeed_all_usr/fix_usr",
    headphone_number,
};

constexpr TextStyle number_style{.size = 54, .outline = 1};
constexpr int updates_until_trusted = updates_per_second / 4;
constexpr afp_math::Channels pink_tint{1.0F, 0.0F, 0.5F, 1.0F};
constexpr afp_math::Channels blue_tint{0.0F, 0.5F, 1.0F, 1.0F};

std::wstring words_of(Setting setting, const SettingState& state)
{
    return setting == Setting::lane_speed ? tenths(state.value) : signed_offset(state.value, state.unit);
}

}

std::wstring signed_offset(int value, OffsetUnit unit)
{
    const wchar_t* const sign = value > 0 ? L"+" : L"";
    return std::format(L"{}{}{}", sign, value, unit == OffsetUnit::millisecond ? L"ms" : L"");
}

std::wstring tenths(int value)
{
    return std::format(L"{}.{}", value / units::decimal_base, std::abs(value) % units::decimal_base);
}

OptionsPage::OptionsPage(AssetLibrary& assets)
    : m_assets(&assets), m_layer(assets.required_animation("page_option"), Entrance::played),
      m_swap(std::format("{}/deluxe_on_off_usr", swap_group)),
      m_louder("option_headphone_volume_usr/headphone_volume_plus_usr"),
      m_quieter("option_headphone_volume_usr/headphone_volume_minus_usr")
{
    m_swap.set_lit_when_held(false);
    for (const MenuPlan& plan : menu_plans) {
        m_menus.emplace_back(plan);
    }
    for (const SliderPlan& plan : slider_plans) {
        m_sliders.emplace_back(plan);
    }
}

void OptionsPage::hide_unused()
{
    for (const char* path : unused_clips) {
        if (MovieClip* clip = m_layer.clip().find(path)) {
            clip->show(false);
        }
    }
}

void OptionsPage::open(const Settings& settings, Requests& requests)
{
    if (m_layer.wanted()) {
        return;
    }
    m_layer.open();
    m_shown = settings;
    m_updates_to_trust.fill(0);
    hide_unused();
    for (SettingMenu& menu : m_menus) {
        menu.start(m_layer.clip(), *m_assets, m_shown[menu.plan().setting].value);
    }
    for (SettingSlider& slider : m_sliders) {
        slider.start(m_layer.clip());
    }
    m_swap.reset();
    m_louder.reset();
    m_quieter.reset();
    m_swap_shown = -1;
    show_switch();
    requests.emplace_back(Cue::page_open);
}

void OptionsPage::close(Requests& requests)
{
    if (m_layer.wanted()) {
        m_layer.close();
        requests.emplace_back(Cue::close);
    }
}

void OptionsPage::follow(const Settings& settings)
{
    for (std::size_t index = 0; index < setting_count; ++index) {
        const auto setting = static_cast<Setting>(index);
        int& updates = m_updates_to_trust[index];
        const int chosen = m_shown[setting].value;
        m_shown[setting] = settings[setting];
        if (updates > 0 && settings[setting].value != chosen) {
            m_shown[setting].value = chosen;
            --updates;
        }
    }
}

void OptionsPage::change(Setting setting, int value, Requests& requests)
{
    m_shown[setting].value = value;
    m_updates_to_trust[static_cast<std::size_t>(setting)] = updates_until_trusted;
    requests.emplace_back(Change{.setting = setting, .value = value});
}

bool OptionsPage::update_menus(Contacts contacts, Requests& requests)
{
    MovieClip& page = m_layer.clip();
    bool covered = false;
    for (SettingMenu& menu : m_menus) {
        const Setting setting = menu.plan().setting;
        menu.show_chosen(page, m_shown[setting].value);
        const std::optional<int> clicked = menu.update(page, contacts, !covered);
        if (clicked) {
            requests.emplace_back(Cue::choose);
        }
        if (clicked && *clicked != m_shown[setting].value) {
            change(setting, *clicked, requests);
        }
        covered = covered || menu.covers(page, contacts);
    }
    return covered;
}

void OptionsPage::show_switch()
{
    const int swapped = m_shown[Setting::judgement_swapped].value;
    MovieClip* group = m_layer.clip().find(swap_group);
    if (swapped == m_swap_shown || group == nullptr) {
        return;
    }
    m_swap_shown = swapped;
    if (MovieClip* state = group->find("deluxe_on_off_usr")) {
        state->go_to_and_play(swapped != 0 ? "select" : "no_select");
    }
    const auto tint = [&](const char* name, const afp_math::Channels& color) {
        if (MovieClip* clip = group->find(name)) {
            clip->set_color(color);
        }
    };
    tint("color_early_usr", swapped != 0 ? blue_tint : pink_tint);
    tint("color_late_usr", swapped != 0 ? pink_tint : blue_tint);
}

void OptionsPage::update_switch(Contacts contacts, Requests& requests)
{
    m_swap.update(m_layer.clip(), contacts);
    if (m_swap.clicked()) {
        requests.emplace_back(Cue::choose);
        change(Setting::judgement_swapped, m_shown[Setting::judgement_swapped].value == 0 ? 1 : 0, requests);
    }
    show_switch();
}

void OptionsPage::update_sliders(Contacts contacts, Requests& requests)
{
    m_slide_cue.count_update();
    for (SettingSlider& slider : m_sliders) {
        const Setting setting = slider.plan().setting;
        const std::optional<SliderMove> move = slider.update(m_layer.clip(), contacts, m_shown[setting]);
        if (!move) {
            continue;
        }
        change(setting, move->value, requests);
        if (!move->dragged) {
            requests.emplace_back(Cue::choose);
        } else if (m_slide_cue.due()) {
            requests.emplace_back(Cue::slide);
        }
    }
}

void OptionsPage::update_headphones(Contacts contacts, Requests& requests)
{
    m_louder.update(m_layer.clip(), contacts);
    m_quieter.update(m_layer.clip(), contacts);
    const SettingState& state = m_shown[Setting::headphones];
    const int step = static_cast<int>(m_louder.clicked()) - static_cast<int>(m_quieter.clicked());
    if (step == 0) {
        return;
    }
    requests.emplace_back(Cue::choose);
    const int value = std::clamp(state.value + step, state.least, state.most);
    if (value != state.value) {
        change(Setting::headphones, value, requests);
    }
}

void OptionsPage::update(Contacts contacts, const Settings& settings, Requests& requests)
{
    if (m_layer.closed()) {
        return;
    }
    follow(settings);
    const Contacts taken = m_layer.ready() ? contacts : Contacts{};
    const bool covered = update_menus(taken, requests);
    const Contacts left = covered ? Contacts{} : taken;
    update_switch(left, requests);
    update_sliders(left, requests);
    update_headphones(left, requests);
    m_layer.update();
}

void OptionsPage::draw_number(DrawList& list, TextSource& texts, const std::string& path, const std::wstring& words)
{
    const MovieClip* clip = m_layer.clip().find(path);
    if (clip == nullptr) {
        return;
    }
    draw_text(list, texts.text(number_style, words), {.at = clip->world_position(), .color = clip->world_color()});
}

void OptionsPage::draw(DrawList& list, TextSource& texts)
{
    if (m_layer.closed()) {
        return;
    }
    m_layer.draw(list);
    for (const SettingSlider& slider : m_sliders) {
        const Setting setting = slider.plan().setting;
        draw_number(list, texts, slider.number_path(), words_of(setting, m_shown[setting]));
    }
    draw_number(list, texts, headphone_number, std::to_wstring(m_shown[Setting::headphones].value));
}

}
