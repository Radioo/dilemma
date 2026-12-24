#include "sub_screen/image_file.h"

#include <windows.h>

#include <wincodec.h>
#include <wrl/client.h>

#include <cstddef>
#include <format>
#include <stdexcept>

namespace dilemma::sub_screen {

namespace {

using Microsoft::WRL::ComPtr;

constexpr UINT bytes_per_pixel = 4;

class ComThread {
public:
    ComThread() : m_result(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
    ComThread(const ComThread&) = delete;
    ComThread(ComThread&&) = delete;
    ComThread& operator=(const ComThread&) = delete;
    ComThread& operator=(ComThread&&) = delete;
    ~ComThread()
    {
        if (SUCCEEDED(m_result)) {
            CoUninitialize();
        }
    }

private:
    HRESULT m_result;
};

void check(HRESULT result, const std::filesystem::path& file)
{
    if (FAILED(result)) {
        throw std::runtime_error(std::format("{} is no picture Windows can read", file.string()));
    }
}

TextureSheet decoded(const std::filesystem::path& file)
{
    ComPtr<IWICImagingFactory> factory;
    check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)), file);
    ComPtr<IWICBitmapDecoder> decoder;
    check(factory->CreateDecoderFromFilename(
              file.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder),
        file);
    ComPtr<IWICBitmapFrameDecode> frame;
    check(decoder->GetFrame(0, &frame), file);
    ComPtr<IWICBitmapSource> picture;
    check(WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA, frame.Get(), &picture), file);
    UINT width = 0;
    UINT height = 0;
    check(picture->GetSize(&width, &height), file);
    const UINT row = width * bytes_per_pixel;
    TextureSheet sheet{.width = static_cast<int>(width), .height = static_cast<int>(height)};
    sheet.pixels.resize(static_cast<std::size_t>(row) * height);
    check(picture->CopyPixels(nullptr, row, row * height, sheet.pixels.data()), file);
    return sheet;
}

}

TextureSheets read_png_file(const std::filesystem::path& file)
{
    const ComThread com;
    TextureSheets textures;
    textures.sheets.push_back(decoded(file));
    const TextureSheet& sheet = textures.sheets.front();
    textures.images.emplace(file.stem().string(), SheetImage{.area = {.right = sheet.width, .bottom = sheet.height}});
    return textures;
}

}
