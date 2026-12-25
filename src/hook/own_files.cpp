#include "hook/own_files.h"

#include <windows.h>

#include <stdexcept>

namespace dilemma {

namespace {

constexpr const wchar_t* file_kind = L"DILEMMA";

HMODULE own_module()
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<const wchar_t*>(&own_module), &module);
    return module;
}

}

std::span<const std::uint8_t> own_file(const wchar_t* name)
{
    HMODULE const module = own_module();
    HRSRC const place = FindResourceW(module, name, file_kind);
    HGLOBAL const loaded = place == nullptr ? nullptr : LoadResource(module, place);
    if (loaded == nullptr) {
        throw std::runtime_error("a file is missing from dilemma.dll");
    }
    return {static_cast<const std::uint8_t*>(LockResource(loaded)), SizeofResource(module, place)};
}

}
