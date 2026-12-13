#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace dilemma {

template <typename T> [[nodiscard]] std::uintptr_t address_of(const T* pointer)
{
    return reinterpret_cast<std::uintptr_t>(pointer);
}

template <typename Fn> [[nodiscard]] Fn function_at(std::uintptr_t address)
{
    return reinterpret_cast<Fn>(address);
}

[[nodiscard]] inline void* pointer_at(std::uintptr_t address)
{
    return reinterpret_cast<void*>(address);
}

template <typename T> [[nodiscard]] T read(std::uintptr_t address)
{
    T value{};
    std::memcpy(static_cast<void*>(&value), reinterpret_cast<const void*>(address), sizeof(T));
    return value;
}

template <typename T> void write(std::uintptr_t address, const T& value)
{
    std::memcpy(reinterpret_cast<void*>(address), static_cast<const void*>(&value), sizeof(T));
}

template <typename T> struct Field {
    std::uintptr_t offset;

    [[nodiscard]] std::uintptr_t at(std::uintptr_t object) const { return object + offset; }
    [[nodiscard]] T get(std::uintptr_t object) const { return read<T>(at(object)); }
    void set(std::uintptr_t object, const T& value) const { write(at(object), value); }
};

struct Records {
    Field<std::uintptr_t> first;
    Field<std::int32_t> count;
    std::uintptr_t stride;

    template <typename Visit> void for_each(std::uintptr_t object, Visit visit) const
    {
        const std::uintptr_t base = first.get(object);
        const std::int32_t total = count.get(object);
        for (std::int32_t i = 0; i < total; ++i) {
            visit(base + static_cast<std::uintptr_t>(i) * stride);
        }
    }
};

inline constexpr std::size_t code_site_size = 5;
using CodeBytes = std::array<std::uint8_t, code_site_size>;

struct CodeSite {
    std::uintptr_t rva;
    CodeBytes bytes;

    [[nodiscard]] std::uintptr_t address(std::uintptr_t module) const { return module + rva; }
    [[nodiscard]] bool matches(std::uintptr_t module) const
    {
        return std::memcmp(reinterpret_cast<const void*>(address(module)), bytes.data(), bytes.size()) == 0;
    }
};

struct PointerSite {
    std::uintptr_t rva;
    std::uintptr_t target_rva;

    [[nodiscard]] std::uintptr_t address(std::uintptr_t module) const { return module + rva; }
    [[nodiscard]] bool matches(std::uintptr_t module) const
    {
        return read<std::uintptr_t>(address(module)) == module + target_rva;
    }
};

}
