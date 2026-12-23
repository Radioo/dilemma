#pragma once

#include "core/tick_grid.h"
#include "hook/display_scan.h"
#include "hook/qpc_wait.h"

#include <windows.h>

#include <d3d9.h>

#include <cstdint>

namespace dilemma {

enum class Picture : std::uint8_t {
    of_the_frame,
    between_frames,
    whole_frame
};

class PicturePace {
public:
    bool set_up(D3DPRESENT_PARAMETERS& parameters);
    void start_update(std::int64_t period);
    void wait() const;
    [[nodiscard]] bool present(Picture picture);
    [[nodiscard]] TickGrid& grid() { return m_grid; }
    [[nodiscard]] std::int64_t frequency() const { return m_wait.frequency(); }

private:
    TickGrid m_grid;
    QpcWait m_wait;
    DisplayScan m_scan;
    HWND m_window = nullptr;
};

}
