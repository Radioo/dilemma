#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/layer.h"
#include "sub_screen/request.h"
#include "sub_screen/setting_menu.h"
#include "sub_screen/setting_slider.h"
#include "sub_screen/settings.h"
#include "sub_screen/slide_cue.h"
#include "sub_screen/text.h"

#include <array>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

class OptionsPage {
public:
    explicit OptionsPage(AssetLibrary& assets);

    void open(const Settings& settings, Requests& requests);
    void close(Requests& requests);
    void update(Contacts contacts, const Settings& settings, Requests& requests);
    void draw(DrawList& list, TextSource& texts);

    [[nodiscard]] bool closed() const { return m_layer.closed(); }
    [[nodiscard]] bool ready() const { return m_layer.ready(); }

private:
    void hide_unused();
    void follow(const Settings& settings);
    [[nodiscard]] bool update_menus(Contacts contacts, Requests& requests);
    void update_switch(Contacts contacts, Requests& requests);
    void update_sliders(Contacts contacts, Requests& requests);
    void update_headphones(Contacts contacts, Requests& requests);
    void show_switch();
    void change(Setting setting, int value, Requests& requests);
    void draw_number(DrawList& list, TextSource& texts, const std::string& path, const std::wstring& words);

    AssetLibrary* m_assets;
    Layer m_layer;
    Settings m_shown;
    std::array<int, setting_count> m_updates_to_trust{};
    std::vector<SettingMenu> m_menus;
    std::vector<SettingSlider> m_sliders;
    TouchButton m_swap;
    TouchButton m_louder;
    TouchButton m_quieter;
    int m_swap_shown = 0;
    SlideCue m_slide_cue;
};

[[nodiscard]] std::wstring signed_offset(int value, OffsetUnit unit);
[[nodiscard]] std::wstring tenths(int value);

}
