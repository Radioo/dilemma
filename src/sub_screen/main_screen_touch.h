#pragma once

#include "sub_screen/contact_tracker.h"

#include <windows.h>

namespace dilemma::sub_screen::main_screen_touch {

void listen(HWND window, ContactTracker& contacts);

}
