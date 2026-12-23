#include "features/picture_pace.h"

#include "core/display_sync.h"
#include "hook/game_log.h"

#include <cstdint>
#include <format>

namespace dilemma {

namespace {

constexpr DWORD smooth_refresh_hz = 120;
constexpr std::int64_t pictures_per_frame = 2;

bool offers_smooth_refresh(const D3DPRESENT_PARAMETERS& parameters)
{
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &mode) != FALSE; ++i) {
        if (mode.dmPelsWidth == parameters.BackBufferWidth && mode.dmPelsHeight == parameters.BackBufferHeight
            && mode.dmDisplayFrequency == smooth_refresh_hz) {
            return true;
        }
    }
    return false;
}

}

bool PicturePace::set_up(D3DPRESENT_PARAMETERS& parameters)
{
    m_window = parameters.hDeviceWindow;
    if (parameters.Windowed != FALSE || !offers_smooth_refresh(parameters)) {
        return false;
    }
    parameters.FullScreen_RefreshRateInHz = smooth_refresh_hz;
    game_log::write(std::format("fps: full screen at {} Hz", smooth_refresh_hz));
    return true;
}

void PicturePace::start_update(std::int64_t period)
{
    m_grid.start_tick(QpcWait::now(), period, m_wait.frequency());
}

void PicturePace::wait() const
{
    m_wait.until(m_grid.display_time());
}

bool PicturePace::present(Picture picture)
{
    if (picture != Picture::whole_frame && m_grid.too_late_to_present(QpcWait::now())) {
        return false;
    }
    m_scan.follow(m_window);
    wait();
    const bool every_picture = display_sync::shows_every_picture(m_scan.refresh_hz());
    if (!every_picture && picture == Picture::between_frames) {
        return false;
    }
    const std::int64_t shown_period = m_grid.picture_period() * (every_picture ? 1 : pictures_per_frame);
    m_grid.slide(display_sync::picture_shift(m_scan.now(m_wait.frequency()), shown_period));
    return true;
}

}
