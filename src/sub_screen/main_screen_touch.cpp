#include "sub_screen/main_screen_touch.h"

#include "core/memory.h"
#include "hook/game_log.h"
#include "sub_screen/main_screen_place.h"
#include "sub_screen/touch_event.h"
#include "sub_screen/touch_input.h"

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <exception>
#include <format>

namespace dilemma::sub_screen::main_screen_touch {

namespace {

constexpr int degrees_per_turn = 90;

HWND g_window = nullptr;
ContactTracker* g_contacts = nullptr;
bool g_logged = false;

Turn turn_of(const wchar_t* display)
{
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    if (EnumDisplaySettingsExW(display, ENUM_CURRENT_SETTINGS, &mode, 0) == FALSE) {
        return Turn::none;
    }
    switch (mode.dmDisplayOrientation) {
    case DMDO_90:
        return Turn::quarter;
    case DMDO_180:
        return Turn::half;
    case DMDO_270:
        return Turn::three_quarters;
    default:
        return Turn::none;
    }
}

MainScreen screen_under(const POINT& at)
{
    MONITORINFOEXW details{};
    details.cbSize = sizeof(details);
    GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST), &details);
    const RECT& place = details.rcMonitor;
    return {.area
        = {.left = place.left, .top = place.top, .width = place.right - place.left, .height = place.bottom - place.top},
        .turn = turn_of(details.szDevice)};
}

void log_first_touch(const MainScreen& screen)
{
    if (!g_logged) {
        g_logged = true;
        game_log::write(std::format("sub screen: touch arrives on the main screen, {}x{}, turned {} degrees",
            screen.area.width, screen.area.height, static_cast<int>(screen.turn) * degrees_per_turn));
    }
}

void pass_on(const MSG& message)
{
    if (message.message != WM_TOUCH || message.hwnd != g_window) {
        return;
    }
    TouchEvents events = touches_on_desktop(message.wParam, message.lParam);
    for (TouchEvent& event : events) {
        const MainScreen screen = screen_under({.x = std::lround(event.at.x), .y = std::lround(event.at.y)});
        event.at = panel_point(screen, event.at);
        log_first_touch(screen);
    }
    g_contacts->follow(events);
}

void pass_on_noexcept(const MSG& message) noexcept
{
    try {
        pass_on(message);
    } catch (const std::exception&) {
        return;
    }
}

LRESULT CALLBACK on_queued_message(int code, WPARAM removal, LPARAM parameter) noexcept
{
    if (code == HC_ACTION && removal == PM_REMOVE) {
        pass_on_noexcept(read<MSG>(static_cast<std::uintptr_t>(parameter)));
    }
    return CallNextHookEx(nullptr, code, removal, parameter);
}

LRESULT CALLBACK on_sent_message(int code, WPARAM sender, LPARAM parameter) noexcept
{
    if (code == HC_ACTION) {
        const auto sent = read<CWPSTRUCT>(static_cast<std::uintptr_t>(parameter));
        pass_on_noexcept({.hwnd = sent.hwnd, .message = sent.message, .wParam = sent.wParam, .lParam = sent.lParam});
    }
    return CallNextHookEx(nullptr, code, sender, parameter);
}

}

void listen(HWND window, ContactTracker& contacts)
{
    g_window = window;
    g_contacts = &contacts;
    accept_touch(window);
    const DWORD thread = GetCurrentThreadId();
    const bool listening = SetWindowsHookExW(WH_GETMESSAGE, on_queued_message, nullptr, thread) != nullptr
        && SetWindowsHookExW(WH_CALLWNDPROC, on_sent_message, nullptr, thread) != nullptr;
    if (!listening) {
        game_log::write(std::format("sub screen: no touch from the main screen, error {}", GetLastError()));
    }
}

}
