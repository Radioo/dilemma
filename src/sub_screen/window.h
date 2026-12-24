#pragma once

#include "sub_screen/contact_tracker.h"
#include "sub_screen/quad_renderer.h"

#include <windows.h>

#include <optional>

namespace dilemma::sub_screen {

struct WindowArea {
    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
};

enum class WindowFrame {
    none,
    title_bar
};

using CreateWindowFn = decltype(&CreateWindowExA);

struct WindowPlan {
    HWND main_window = nullptr;
    WindowArea area;
    WindowFrame frame = WindowFrame::none;
};

class Window {
public:
    Window(CreateWindowFn create, const WindowPlan& plan);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    void handle_messages() const;
    [[nodiscard]] HWND handle() const { return m_window; }
    [[nodiscard]] ContactTracker& contacts() { return m_contacts; }

private:
    static LRESULT CALLBACK on_message(HWND window, UINT message, WPARAM first, LPARAM second) noexcept;
    [[nodiscard]] std::optional<LRESULT> handle(UINT message, WPARAM first, LPARAM second);
    [[nodiscard]] std::optional<LRESULT> handle_mouse(UINT message, LPARAM second);
    void take_touches(WPARAM contacts, LPARAM touch);
    [[nodiscard]] Point on_screen(const POINT& client) const;

    HWND m_window = nullptr;
    ContactTracker m_contacts;
    bool m_mouse_counts = true;
};

}
