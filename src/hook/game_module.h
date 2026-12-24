#pragma once

#include "core/memory.h"

#include <safetyhook.hpp>

#include <windows.h>

#include <array>
#include <cstdint>
#include <span>
#include <type_traits>

namespace dilemma::game {

[[nodiscard]] HMODULE wait_for_module(const char* name);
void attach(std::uintptr_t soundvoltex);
[[nodiscard]] std::uintptr_t base();

[[nodiscard]] inline std::uintptr_t address(std::uintptr_t rva)
{
    return base() + rva;
}

template <typename T> struct Global {
    std::uintptr_t rva;

    [[nodiscard]] std::uintptr_t address() const { return game::address(rva); }
    [[nodiscard]] T get() const { return read<T>(address()); }
    void set(const T& value) const { write(address(), value); }
};

template <typename Fn> struct Function {
    std::uintptr_t rva;

    [[nodiscard]] Fn get() const { return reinterpret_cast<Fn>(address(rva)); }
};

[[nodiscard]] std::uintptr_t module_base(HMODULE module);

template <typename Fn> [[nodiscard]] Fn export_of(HMODULE module, const char* name)
{
    return reinterpret_cast<Fn>(GetProcAddress(module, name));
}

[[nodiscard]] bool matches(const CodeSite& site);
[[nodiscard]] bool matches(const PointerSite& site);
bool replace_pointer(const PointerSite& site, const void* destination);
[[nodiscard]] safetyhook::MidHook mid_hook_at(const CodeSite& site, safetyhook::MidHookFn callback);
[[nodiscard]] safetyhook::MidHook mid_hook_address(std::uintptr_t address, safetyhook::MidHookFn callback);
[[nodiscard]] safetyhook::InlineHook inline_hook_at(const CodeSite& site, void* destination);
bool redirect_call(const CodeSite& site, const void* destination);
bool patch_code(const CodeSite& site, std::span<const std::uint8_t> replacement);
void replace_import(std::uintptr_t slot, const void* replacement);
void load_all_pages(HMODULE module);

template <typename Fn>
    requires std::is_function_v<Fn>
[[nodiscard]] const void* code_pointer(Fn* function)
{
    return reinterpret_cast<const void*>(function);
}

template <typename Fn>
    requires std::is_function_v<Fn>
[[nodiscard]] std::uintptr_t code_address(Fn* function)
{
    return reinterpret_cast<std::uintptr_t>(function);
}

template <typename Fn>
    requires std::is_function_v<Fn>
[[nodiscard]] safetyhook::InlineHook inline_hook_at(const CodeSite& site, Fn* destination)
{
    return inline_hook_at(site, const_cast<void*>(code_pointer(destination)));
}

template <typename Fn>
    requires std::is_function_v<Fn>
[[nodiscard]] safetyhook::InlineHook inline_hook_address(std::uintptr_t target, Fn* destination)
{
    return safetyhook::create_inline(pointer_at(target), const_cast<void*>(code_pointer(destination)));
}

template <typename Fn>
    requires std::is_function_v<Fn>
[[nodiscard]] safetyhook::InlineHook inline_hook_export(HMODULE module, const char* name, Fn* destination)
{
    void* const target = reinterpret_cast<void*>(GetProcAddress(module, name));
    if (target == nullptr) {
        return {};
    }
    return safetyhook::create_inline(target, const_cast<void*>(code_pointer(destination)));
}

template <typename Fn>
    requires std::is_function_v<Fn>
bool replace_pointer(const PointerSite& site, Fn* destination)
{
    return replace_pointer(site, code_pointer(destination));
}

template <typename Fn>
    requires std::is_function_v<Fn>
bool redirect_call(const CodeSite& site, Fn* destination)
{
    return redirect_call(site, code_pointer(destination));
}

template <typename Fn>
    requires std::is_function_v<Fn>
void replace_import(std::uintptr_t slot, Fn* replacement)
{
    replace_import(slot, code_pointer(replacement));
}

struct CodePatch {
    CodeSite site;
    CodeBytes replacement;
};

struct ConstantOperand {
    CodeSite site;
    const void* replacement;
};

bool patch_constant_operand(const ConstantOperand& operand);

template <std::size_t N> void patch_all(const std::array<CodePatch, N>& patches)
{
    for (const CodePatch& patch : patches) {
        patch_code(patch.site, patch.replacement);
    }
}

template <std::size_t N> void patch_all(const std::array<ConstantOperand, N>& operands)
{
    for (const ConstantOperand& operand : operands) {
        patch_constant_operand(operand);
    }
}

}
