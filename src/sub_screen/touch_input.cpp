#include "sub_screen/touch_input.h"

#include "core/memory.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <cstdint>
#include <format>
#include <vector>

namespace dilemma::sub_screen {

namespace {

constexpr float parts_per_pixel = 100.0F;

using SetWindowFeedbackSettingFn = decltype(&SetWindowFeedbackSetting);

void turn_off_touch_marks(HWND window)
{
    const auto set_feedback
        = game::export_of<SetWindowFeedbackSettingFn>(GetModuleHandleW(L"user32.dll"), "SetWindowFeedbackSetting");
    if (set_feedback != nullptr) {
        const BOOL shown = FALSE;
        set_feedback(window, FEEDBACK_TOUCH_CONTACTVISUALIZATION, 0, sizeof(shown), &shown);
    }
}

TouchStep step_of(DWORD flags)
{
    if ((flags & TOUCHEVENTF_UP) != 0) {
        return TouchStep::up;
    }
    return (flags & TOUCHEVENTF_DOWN) != 0 ? TouchStep::down : TouchStep::move;
}

}

void accept_touch(HWND window)
{
    if (RegisterTouchWindow(window, TWF_FINETOUCH | TWF_WANTPALM) == FALSE) {
        game_log::write(std::format("sub screen: Windows refused touch, error {}", GetLastError()));
    }
    turn_off_touch_marks(window);
}

TouchEvents touches_on_desktop(WPARAM contacts, LPARAM touch)
{
    std::vector<TOUCHINPUT> inputs(LOWORD(contacts));
    auto* const handle = static_cast<HTOUCHINPUT>(pointer_at(static_cast<std::uintptr_t>(touch)));
    if (GetTouchInputInfo(handle, static_cast<UINT>(inputs.size()), inputs.data(), sizeof(TOUCHINPUT)) == FALSE) {
        return {};
    }
    TouchEvents events;
    for (const TOUCHINPUT& input : inputs) {
        events.push_back({.pointer = input.dwID,
            .step = step_of(input.dwFlags),
            .at = {.x = static_cast<float>(input.x) / parts_per_pixel,
                .y = static_cast<float>(input.y) / parts_per_pixel}});
    }
    return events;
}

}
