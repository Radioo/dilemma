#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/request.h"
#include "sub_screen/touch_button.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

struct MenuEntry {
    const char* clip;
    const char* animation;
};

struct MenuPlan {
    Setting setting{};
    const char* path;
    std::span<const MenuEntry> entries;
};

class SettingMenu {
public:
    explicit SettingMenu(const MenuPlan& plan);

    void start(MovieClip& page, AssetLibrary& assets, int chosen);
    [[nodiscard]] std::optional<int> update(MovieClip& page, Contacts contacts, bool takes_touches);
    void show_chosen(MovieClip& page, int chosen);

    [[nodiscard]] bool covers(MovieClip& page, Contacts contacts) const;
    [[nodiscard]] bool open() const { return m_phase != Phase::closed; }
    [[nodiscard]] const MenuPlan& plan() const { return m_plan; }

private:
    enum class Phase {
        closed,
        opening,
        ready,
        closing
    };

    void start_opening(MovieClip& menu);
    void start_closing(MovieClip& menu);
    void move(MovieClip& menu);
    void fade_entries(MovieClip& menu, float part) const;
    [[nodiscard]] std::optional<int> clicked_entry() const;

    MenuPlan m_plan;
    std::vector<TouchButton> m_buttons;
    Phase m_phase = Phase::closed;
    int m_chosen = 0;
};

}
