#pragma once

#include "sub_screen/touch_event.h"

#include <windows.h>

namespace dilemma::sub_screen {

void accept_touch(HWND window);
[[nodiscard]] TouchEvents touches_on_desktop(WPARAM contacts, LPARAM touch);

}
