#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/layer.h"
#include "sub_screen/touch_button.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

enum class Tab {
    home,
    options,
    search,
    result
};

struct FrameTouches {
    std::optional<Tab> tab;
    bool pad = false;
};

class CommonFrame {
public:
    explicit CommonFrame(AssetLibrary& assets);

    void open(std::span<const Tab> tabs, Tab current);
    void close() { m_layer.close(); }
    [[nodiscard]] FrameTouches update(Contacts contacts, std::optional<int> seconds_left);
    void draw(DrawList& list) const { m_layer.draw(list); }

    void set_current(Tab current);

    [[nodiscard]] bool closed() const { return m_layer.closed(); }
    [[nodiscard]] bool ready() const { return m_layer.ready(); }

private:
    struct TabButton {
        Tab tab{};
        TouchButton button;
        float brightness = 1.0F;
    };

    void fill_slots(std::span<const Tab> tabs);
    void update_tabs(Contacts contacts, FrameTouches& touches);
    void update_timer(std::optional<int> seconds_left);
    void show_digit(const char* path, const std::string& image);

    AssetLibrary* m_assets;
    Layer m_layer;
    Tab m_current = Tab::home;
    std::vector<TabButton> m_tabs;
    TouchButton m_pad{"tenkey_mini_usr"};
    int m_timer_shown = 0;
    int m_seconds_left = 0;
};

}
