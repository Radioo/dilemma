#include "hook/display_scan.h"

#include <windows.h>

#include <winternl.h>

#include <d3dkmthk.h>

#include <algorithm>
#include <ranges>
#include <string_view>
#include <vector>

namespace dilemma {

namespace {

constexpr int pictures_between_reads = 600;

struct Timing {
    double refresh_hz = 0.0;
    std::uint32_t lines = 0;
};

struct Paths {
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> modes;
};

Paths active_paths()
{
    UINT32 path_count = 0;
    UINT32 mode_count = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &path_count, &mode_count) != ERROR_SUCCESS) {
        return {};
    }
    Paths found{.paths{path_count}, .modes{mode_count}};
    if (QueryDisplayConfig(
            QDC_ONLY_ACTIVE_PATHS, &path_count, found.paths.data(), &mode_count, found.modes.data(), nullptr)
        != ERROR_SUCCESS) {
        return {};
    }
    found.paths.resize(path_count);
    found.modes.resize(mode_count);
    return found;
}

bool draws_to(const DISPLAYCONFIG_PATH_INFO& path, std::wstring_view display_name)
{
    DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
    source.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
    source.header.size = sizeof(source);
    source.header.adapterId = path.sourceInfo.adapterId;
    source.header.id = path.sourceInfo.id;
    return DisplayConfigGetDeviceInfo(&source.header) == ERROR_SUCCESS && display_name == source.viewGdiDeviceName;
}

Timing timing_of(std::wstring_view display_name)
{
    const Paths active = active_paths();
    const auto path = std::ranges::find_if(
        active.paths, [display_name](const auto& candidate) { return draws_to(candidate, display_name); });
    if (path == active.paths.end() || path->targetInfo.modeInfoIdx >= active.modes.size()) {
        return {};
    }
    const DISPLAYCONFIG_MODE_INFO& mode = active.modes[path->targetInfo.modeInfoIdx];
    const DISPLAYCONFIG_VIDEO_SIGNAL_INFO& signal = mode.targetMode.targetVideoSignalInfo;
    if (mode.infoType != DISPLAYCONFIG_MODE_INFO_TYPE_TARGET || signal.vSyncFreq.Denominator == 0) {
        return {};
    }
    return {.refresh_hz = static_cast<double>(signal.vSyncFreq.Numerator) / signal.vSyncFreq.Denominator,
        .lines = signal.totalSize.cy};
}

}

void DisplayScan::follow(HWND window)
{
    const HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY);
    if (monitor != m_monitor || m_pictures_until_read == 0) {
        read_timing(monitor);
        m_pictures_until_read = pictures_between_reads;
    }
    --m_pictures_until_read;
}

void DisplayScan::read_timing(HMONITOR monitor)
{
    m_monitor = monitor;
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(monitor, &info);
    const Timing timing = timing_of(info.szDevice);
    m_refresh_hz = timing.refresh_hz;
    m_lines = timing.lines;
    if (std::ranges::equal(m_display_name, info.szDevice)) {
        return;
    }
    std::ranges::copy(info.szDevice, m_display_name.begin());
    D3DKMT_OPENADAPTERFROMGDIDISPLAYNAME display{};
    std::ranges::copy(info.szDevice, display.DeviceName);
    const bool opened = NT_SUCCESS(D3DKMTOpenAdapterFromGdiDisplayName(&display));
    m_adapter = opened ? display.hAdapter : 0;
    m_source = display.VidPnSourceId;
}

double DisplayScan::refresh_hz() const
{
    return m_refresh_hz;
}

display_sync::Refresh DisplayScan::now(std::int64_t frequency) const
{
    D3DKMT_GETSCANLINE scan{};
    scan.hAdapter = m_adapter;
    scan.VidPnSourceId = m_source;
    if (m_adapter == 0 || m_lines == 0 || m_refresh_hz <= 0.0 || !NT_SUCCESS(D3DKMTGetScanLine(&scan))) {
        return {};
    }
    return {.period = static_cast<std::int64_t>(static_cast<double>(frequency) / m_refresh_hz),
        .position = static_cast<double>(scan.ScanLine) / m_lines};
}

}
