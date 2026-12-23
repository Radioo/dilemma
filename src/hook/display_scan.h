#pragma once

#include "core/display_sync.h"

#include <windows.h>

#include <array>
#include <cstdint>

namespace dilemma {

class DisplayScan {
public:
    void follow(HWND window);

    [[nodiscard]] double refresh_hz() const;
    [[nodiscard]] display_sync::Refresh now(std::int64_t frequency) const;

private:
    void read_timing(HMONITOR monitor);

    HMONITOR m_monitor = nullptr;
    int m_pictures_until_read = 0;
    double m_refresh_hz = 0.0;
    std::uint32_t m_lines = 0;
    std::array<wchar_t, CCHDEVICENAME> m_display_name{};
    std::uint32_t m_adapter = 0;
    std::uint32_t m_source = 0;
};

}
