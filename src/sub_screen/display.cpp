#include "sub_screen/display.h"

#include "hook/game_log.h"
#include "hook/game_module.h"
#include "sub_screen/heads.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <exception>
#include <format>
#include <optional>
#include <vector>

namespace dilemma::sub_screen {

namespace {

using Microsoft::WRL::ComPtr;

constexpr std::uintptr_t create_device_method = 16;
constexpr std::uintptr_t create_device_ex_method = 20;
constexpr D3DFORMAT mode_format = D3DFMT_X8R8G8B8;
constexpr D3DDISPLAYMODE windowed_mode{.Width = 1920, .Height = 1080, .RefreshRate = 0, .Format = mode_format};

struct DeviceRequest {
    IDirect3D9* direct3d = nullptr;
    UINT adapter = 0;
    D3DDEVTYPE type = D3DDEVTYPE_HAL;
    HWND focus = nullptr;
    DWORD flags = 0;
    D3DPRESENT_PARAMETERS* parameters = nullptr;
    D3DDISPLAYMODEEX* mode = nullptr;
    IDirect3DDevice9** device = nullptr;
    bool extended = false;
};

struct Opening {
    CreateWindowFn create_window = nullptr;
    safetyhook::InlineHook create_device;
    safetyhook::InlineHook create_device_ex;
    bool creating = false;
    D3DPRESENT_PARAMETERS main{};
    std::unique_ptr<Window> window;
};

std::unique_ptr<Opening> g_opening;

struct SecondHead {
    UINT adapter = 0;
    UINT heads = 0;
};

std::optional<SecondHead> second_head(const DeviceRequest& request)
{
    D3DCAPS9 main{};
    if (FAILED(request.direct3d->GetDeviceCaps(request.adapter, request.type, &main))) {
        return std::nullopt;
    }
    for (UINT adapter = 0; adapter < request.direct3d->GetAdapterCount(); ++adapter) {
        D3DCAPS9 other{};
        if (SUCCEEDED(request.direct3d->GetDeviceCaps(adapter, request.type, &other))
            && other.MasterAdapterOrdinal == request.adapter && other.AdapterOrdinalInGroup == 1) {
            return SecondHead{.adapter = adapter, .heads = main.NumberOfAdaptersInGroup};
        }
    }
    return std::nullopt;
}

D3DDISPLAYMODE mode_of(IDirect3D9* direct3d, UINT adapter)
{
    std::vector<D3DDISPLAYMODE> offered;
    for (UINT number = 0; number < direct3d->GetAdapterModeCount(adapter, mode_format); ++number) {
        D3DDISPLAYMODE mode{};
        if (SUCCEEDED(direct3d->EnumAdapterModes(adapter, mode_format, number, &mode))) {
            offered.push_back(mode);
        }
    }
    D3DDISPLAYMODE desktop{};
    direct3d->GetAdapterDisplayMode(adapter, &desktop);
    return sub_head_mode(offered, desktop);
}

WindowArea monitor_area(IDirect3D9* direct3d, UINT adapter)
{
    MONITORINFO details{};
    details.cbSize = sizeof(details);
    GetMonitorInfoW(direct3d->GetAdapterMonitor(adapter), &details);
    const RECT& place = details.rcMonitor;
    return {
        .left = place.left, .top = place.top, .width = place.right - place.left, .height = place.bottom - place.top};
}

HRESULT create_as_asked(const DeviceRequest& request)
{
    if (request.extended) {
        return g_opening->create_device_ex.stdcall<HRESULT>(request.direct3d, request.adapter, request.type,
            request.focus, request.flags, request.parameters, request.mode, request.device);
    }
    return g_opening->create_device.stdcall<HRESULT>(request.direct3d, request.adapter, request.type, request.focus,
        request.flags, request.parameters, request.device);
}

HRESULT create_with_two_heads(const DeviceRequest& request, const SecondHead& second)
{
    const D3DDISPLAYMODE mode = mode_of(request.direct3d, second.adapter);
    g_opening->window = std::make_unique<Window>(g_opening->create_window,
        WindowPlan{
            .main_window = request.parameters->hDeviceWindow, .area = monitor_area(request.direct3d, second.adapter)});
    std::vector<D3DPRESENT_PARAMETERS> parameters
        = group_parameters(*request.parameters, {.window = g_opening->window->handle(), .mode = mode}, second.heads);
    std::vector<D3DDISPLAYMODEEX> modes;
    DeviceRequest shared = request;
    if (request.mode != nullptr) {
        modes = group_modes(*request.mode, mode, second.heads);
        shared.mode = modes.data();
    }
    shared.flags |= D3DCREATE_ADAPTERGROUP_DEVICE;
    shared.parameters = parameters.data();
    const HRESULT result = create_as_asked(shared);
    if (SUCCEEDED(result)) {
        *request.parameters = parameters.front();
        game_log::write(
            std::format("sub screen: second head at {}x{}, {} Hz", mode.Width, mode.Height, mode.RefreshRate));
        return result;
    }
    game_log::write(std::format("sub screen: not shown, Direct3D refused a device with two heads, error {:08X}",
        static_cast<std::uint32_t>(result)));
    g_opening->window.reset();
    return create_as_asked(request);
}

HRESULT create_with_window(const DeviceRequest& request)
{
    const HRESULT result = create_as_asked(request);
    if (SUCCEEDED(result)) {
        g_opening->window = std::make_unique<Window>(g_opening->create_window,
            WindowPlan{.main_window = request.parameters->hDeviceWindow,
                .area = {.left = static_cast<int>(request.parameters->BackBufferWidth),
                    .width = static_cast<int>(windowed_mode.Width),
                    .height = static_cast<int>(windowed_mode.Height)},
                .frame = WindowFrame::title_bar});
    }
    return result;
}

HRESULT create_shared(const DeviceRequest& request)
{
    if (request.parameters->Windowed != FALSE) {
        return create_with_window(request);
    }
    if (const std::optional<SecondHead> second = second_head(request)) {
        return create_with_two_heads(request, *second);
    }
    game_log::write("sub screen: not shown, the graphics card of the main screen has no second monitor");
    return create_as_asked(request);
}

HRESULT create_shared_or_alone(const DeviceRequest& request)
{
    try {
        return create_shared(request);
    } catch (const std::exception& error) {
        game_log::write(std::format("sub screen: not shown, {}", error.what()));
        return *request.device != nullptr ? D3D_OK : create_as_asked(request);
    }
}

HRESULT create(const DeviceRequest& request) noexcept
{
    try {
        if (std::exchange(g_opening->creating, true)) {
            return create_as_asked(request);
        }
        g_opening->main = *request.parameters;
        const HRESULT result = create_shared_or_alone(request);
        g_opening->creating = false;
        return result;
    } catch (const std::exception&) {
        return D3DERR_NOTAVAILABLE;
    }
}

HRESULT STDMETHODCALLTYPE on_create_device(IDirect3D9* direct3d, UINT adapter, D3DDEVTYPE type, HWND focus, DWORD flags,
    D3DPRESENT_PARAMETERS* parameters, IDirect3DDevice9** device) noexcept
{
    return create({.direct3d = direct3d,
        .adapter = adapter,
        .type = type,
        .focus = focus,
        .flags = flags,
        .parameters = parameters,
        .device = device});
}

HRESULT STDMETHODCALLTYPE on_create_device_ex(IDirect3D9* direct3d, UINT adapter, D3DDEVTYPE type, HWND focus,
    DWORD flags, D3DPRESENT_PARAMETERS* parameters, D3DDISPLAYMODEEX* mode, IDirect3DDevice9** device) noexcept
{
    return create({.direct3d = direct3d,
        .adapter = adapter,
        .type = type,
        .focus = focus,
        .flags = flags,
        .parameters = parameters,
        .mode = mode,
        .device = device,
        .extended = true});
}

template <typename Interface> std::uintptr_t method_of(Interface* object, std::uintptr_t number)
{
    return read<std::uintptr_t>(read<std::uintptr_t>(address_of(object)) + number * sizeof(std::uintptr_t));
}

ComPtr<IDirect3DSwapChain9> sub_chain_of(IDirect3DDevice9* device, const Opening& opening)
{
    ComPtr<IDirect3DSwapChain9> created;
    if (opening.main.Windowed != FALSE) {
        D3DPRESENT_PARAMETERS parameters
            = sub_head_parameters(opening.main, {.window = opening.window->handle(), .mode = windowed_mode});
        device->CreateAdditionalSwapChain(&parameters, &created);
    }
    ComPtr<IDirect3DSwapChain9> chain;
    return SUCCEEDED(device->GetSwapChain(1, &chain)) ? chain : created;
}

}

void Display::present() const
{
    m_parts.main_chain->Present(nullptr, nullptr, nullptr, nullptr, 0);
    m_parts.sub_chain->Present(nullptr, nullptr, nullptr, nullptr, D3DPRESENT_DONOTWAIT);
}

void share_next_device(IDirect3D9* direct3d, CreateWindowFn create_window)
{
    ComPtr<IUnknown> unwrapped;
    if (FAILED(direct3d->QueryInterface(IID_PPV_ARGS(&unwrapped)))) {
        return;
    }
    g_opening = std::make_unique<Opening>();
    g_opening->create_window = create_window;
    g_opening->create_device
        = game::inline_hook_address(method_of(unwrapped.Get(), create_device_method), on_create_device);
    if (ComPtr<IDirect3D9Ex> extended; SUCCEEDED(unwrapped.As(&extended))) {
        g_opening->create_device_ex
            = game::inline_hook_address(method_of(extended.Get(), create_device_ex_method), on_create_device_ex);
    }
}

std::unique_ptr<Display> open_display(IDirect3DDevice9* device)
{
    const std::unique_ptr<Opening> opening = std::exchange(g_opening, nullptr);
    if (!opening || !opening->window) {
        return nullptr;
    }
    DisplayParts parts{.main_window = opening->main.hDeviceWindow, .sub_chain = sub_chain_of(device, *opening)};
    const bool complete = SUCCEEDED(device->GetSwapChain(0, &parts.main_chain)) && parts.sub_chain
        && SUCCEEDED(parts.sub_chain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &parts.sub_picture));
    if (!complete) {
        game_log::write("sub screen: not shown, the game's device gives no second picture");
        return nullptr;
    }
    parts.window = std::move(opening->window);
    return std::make_unique<Display>(std::move(parts));
}

}
