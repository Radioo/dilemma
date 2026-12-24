#include "hook/game_module.h"

#include "core/relocations.h"

#include <windows.h>

#include <psapi.h>

#include <cstddef>
#include <cstring>

namespace dilemma::game {

namespace {

constexpr DWORD module_poll_ms = 10;
std::uintptr_t g_base = 0;
Relocations g_relocations;

}

HMODULE wait_for_module(const char* name)
{
    HMODULE module = nullptr;
    while ((module = GetModuleHandleA(name)) == nullptr) {
        Sleep(module_poll_ms);
    }
    return module;
}

void attach(std::uintptr_t soundvoltex)
{
    g_base = soundvoltex;
    g_relocations = Relocations::of_module(soundvoltex);
}

std::uintptr_t base()
{
    return g_base;
}

bool matches(const CodeSite& site)
{
    return g_relocations.file_bytes(reinterpret_cast<const std::uint8_t*>(g_base), site.rva) == site.bytes;
}

bool matches(const PointerSite& site)
{
    return site.matches(g_base);
}

bool replace_pointer(const PointerSite& site, const void* destination)
{
    if (!matches(site)) {
        return false;
    }
    const std::uintptr_t slot = site.address(g_base);
    const auto replacement = reinterpret_cast<std::uintptr_t>(destination);
    DWORD protection = 0;
    VirtualProtect(reinterpret_cast<void*>(slot), sizeof(replacement), PAGE_READWRITE, &protection);
    write(slot, replacement);
    VirtualProtect(reinterpret_cast<void*>(slot), sizeof(replacement), protection, &protection);
    return true;
}

safetyhook::MidHook mid_hook_at(const CodeSite& site, safetyhook::MidHookFn callback)
{
    if (!matches(site)) {
        return {};
    }
    return safetyhook::create_mid(reinterpret_cast<void*>(site.address(g_base)), callback);
}

safetyhook::InlineHook inline_hook_at(const CodeSite& site, void* destination)
{
    if (!matches(site)) {
        return {};
    }
    return safetyhook::create_inline(reinterpret_cast<void*>(site.address(g_base)), destination);
}

bool patch_code(const CodeSite& site, std::span<const std::uint8_t> replacement)
{
    if (!matches(site)) {
        return false;
    }
    void* code = reinterpret_cast<void*>(site.address(g_base));
    DWORD protection = 0;
    VirtualProtect(code, replacement.size(), PAGE_EXECUTE_READWRITE, &protection);
    std::memcpy(code, replacement.data(), replacement.size());
    VirtualProtect(code, replacement.size(), protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, replacement.size());
    return true;
}

bool patch_constant_operand(const ConstantOperand& operand)
{
    const auto address = reinterpret_cast<std::uintptr_t>(operand.replacement);
    CodeBytes replacement{operand.site.bytes[0]};
    std::memcpy(replacement.data() + 1, &address, sizeof(address));
    return patch_code(operand.site, replacement);
}

bool redirect_call(const CodeSite& site, const void* destination)
{
    constexpr std::uint8_t call_rel32 = 0xE8;
    constexpr std::size_t call_size = 5;
    if (!matches(site) || site.bytes[0] != call_rel32) {
        return false;
    }
    const std::uintptr_t call = site.address(g_base);
    const auto relative = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(destination) - (call + call_size));
    DWORD protection = 0;
    VirtualProtect(reinterpret_cast<void*>(call + 1), sizeof(relative), PAGE_EXECUTE_READWRITE, &protection);
    write(call + 1, relative);
    VirtualProtect(reinterpret_cast<void*>(call + 1), sizeof(relative), protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(call), call_size);
    return true;
}

std::uintptr_t module_base(HMODULE module)
{
    return reinterpret_cast<std::uintptr_t>(module);
}

safetyhook::MidHook mid_hook_address(std::uintptr_t address, safetyhook::MidHookFn callback)
{
    return safetyhook::create_mid(pointer_at(address), callback);
}

void replace_import(std::uintptr_t slot, const void* replacement)
{
    DWORD protect = 0;
    VirtualProtect(pointer_at(slot), sizeof(replacement), PAGE_READWRITE, &protect);
    write(slot, replacement);
    VirtualProtect(pointer_at(slot), sizeof(replacement), protect, &protect);
}

void load_all_pages(HMODULE module)
{
    MODULEINFO info{};
    GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info));
    WIN32_MEMORY_RANGE_ENTRY pages{.VirtualAddress = info.lpBaseOfDll, .NumberOfBytes = info.SizeOfImage};
    PrefetchVirtualMemory(GetCurrentProcess(), 1, &pages, 0);
}

}
