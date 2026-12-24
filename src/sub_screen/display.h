#pragma once

#include "sub_screen/window.h"

#include <windows.h>

#include <d3d9.h>
#include <wrl/client.h>

#include <memory>

namespace dilemma::sub_screen {

struct DisplayParts {
    std::unique_ptr<Window> window;
    HWND main_window = nullptr;
    Microsoft::WRL::ComPtr<IDirect3DSwapChain9> main_chain;
    Microsoft::WRL::ComPtr<IDirect3DSwapChain9> sub_chain;
    Microsoft::WRL::ComPtr<IDirect3DSurface9> sub_picture;
};

class Display {
public:
    explicit Display(DisplayParts parts) : m_parts(std::move(parts)) {}

    void present() const;
    [[nodiscard]] Window& window() const { return *m_parts.window; }
    [[nodiscard]] HWND main_window() const { return m_parts.main_window; }
    [[nodiscard]] IDirect3DSurface9* picture() const { return m_parts.sub_picture.Get(); }

private:
    DisplayParts m_parts;
};

void share_next_device(IDirect3D9* direct3d, CreateWindowFn create_window);
[[nodiscard]] std::unique_ptr<Display> open_display(IDirect3DDevice9* device);

}
