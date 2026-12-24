#include "sub_screen/window.h"

#include "core/memory.h"
#include "sub_screen/touch_input.h"

#include <windowsx.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>

namespace dilemma::sub_screen {

namespace {

constexpr const char* class_name = "dilemma_sub_screen";
constexpr const char* title_end = " - Sub Screen";
constexpr std::size_t title_room = 128;
constexpr DWORD title_bar_style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
constexpr DWORD never_active = WS_EX_NOACTIVATE;
constexpr std::uint32_t mouse_pointer = 0xFFFFFFFF;

void register_class(HINSTANCE instance, WNDPROC procedure)
{
    const WNDCLASSEXA description{.cbSize = sizeof(WNDCLASSEXA),
        .style = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc = procedure,
        .hInstance = instance,
        .hCursor = LoadCursor(nullptr, IDC_ARROW),
        .hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)),
        .lpszClassName = class_name};
    if (RegisterClassExA(&description) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        throw std::runtime_error("Windows refused the sub screen's window class");
    }
}

std::string title_of_panel(HWND main_window)
{
    std::array<char, title_room> title{};
    GetWindowTextA(main_window, title.data(), static_cast<int>(title.size()));
    return std::string(title.data()) + title_end;
}

POINT point_of(LPARAM position)
{
    return {.x = GET_X_LPARAM(position), .y = GET_Y_LPARAM(position)};
}

}

Window::Window(CreateWindowFn create, const WindowPlan& plan)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);
    register_class(instance, on_message);
    const DWORD style = plan.frame == WindowFrame::none ? WS_POPUP : title_bar_style;
    RECT place{0, 0, plan.area.width, plan.area.height};
    AdjustWindowRectEx(&place, style, FALSE, never_active);
    m_window = create(never_active, class_name, title_of_panel(plan.main_window).c_str(), style, plan.area.left,
        plan.area.top, place.right - place.left, place.bottom - place.top, nullptr, nullptr, instance, nullptr);
    if (m_window == nullptr) {
        throw std::runtime_error("Windows refused the sub screen's window");
    }
    SetWindowLongPtrA(m_window, GWLP_USERDATA, static_cast<LONG_PTR>(address_of(this)));
    accept_touch(m_window);
    ShowWindow(m_window, SW_SHOWNOACTIVATE);
    UpdateWindow(m_window);
}

Window::~Window()
{
    SetWindowLongPtrA(m_window, GWLP_USERDATA, 0);
    DestroyWindow(m_window);
}

void Window::handle_messages() const
{
    MSG message{};
    while (PeekMessageA(&message, m_window, 0, 0, PM_REMOVE) != FALSE) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
}

LRESULT CALLBACK Window::on_message(HWND window, UINT message, WPARAM first, LPARAM second) noexcept
{
    auto* owner
        = static_cast<Window*>(pointer_at(static_cast<std::uintptr_t>(GetWindowLongPtrA(window, GWLP_USERDATA))));
    try {
        if (const std::optional<LRESULT> result
            = owner != nullptr ? owner->handle(message, first, second) : std::nullopt) {
            return *result;
        }
    } catch (const std::exception&) {
        return 0;
    }
    return DefWindowProcA(window, message, first, second);
}

std::optional<LRESULT> Window::handle(UINT message, WPARAM first, LPARAM second)
{
    switch (message) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_CLOSE:
        return 0;
    case WM_ERASEBKGND:
        return TRUE;
    case WM_TOUCH:
        take_touches(first, second);
        return std::nullopt;
    default:
        return m_mouse_counts ? handle_mouse(message, second) : std::nullopt;
    }
}

void Window::take_touches(WPARAM contacts, LPARAM touch)
{
    m_mouse_counts = false;
    TouchEvents events = touches_on_desktop(contacts, touch);
    for (TouchEvent& event : events) {
        POINT at{.x = std::lround(event.at.x), .y = std::lround(event.at.y)};
        ScreenToClient(m_window, &at);
        event.at = on_screen(at);
    }
    m_contacts.follow(events);
}

std::optional<LRESULT> Window::handle_mouse(UINT message, LPARAM second)
{
    switch (message) {
    case WM_LBUTTONDOWN:
        SetCapture(m_window);
        m_contacts.down(mouse_pointer, on_screen(point_of(second)));
        return 0;
    case WM_MOUSEMOVE:
        m_contacts.move(mouse_pointer, on_screen(point_of(second)));
        return 0;
    case WM_LBUTTONUP:
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        m_contacts.up(mouse_pointer);
        return 0;
    default:
        return std::nullopt;
    }
}

Point Window::on_screen(const POINT& client) const
{
    RECT shown{};
    GetClientRect(m_window, &shown);
    return {.x = static_cast<float>(client.x) * screen_width / static_cast<float>(shown.right),
        .y = static_cast<float>(client.y) * screen_height / static_cast<float>(shown.bottom)};
}

}
