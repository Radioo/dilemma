#pragma once

#include "core/memory.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::game {

template <typename T> [[nodiscard]] T stack_value(const safetyhook::Context& ctx, std::uintptr_t offset)
{
#ifdef _M_X64
    return read<T>(ctx.rsp + offset);
#else
    return read<T>(ctx.esp + offset);
#endif
}

inline void continue_at(safetyhook::Context& ctx, std::uintptr_t address)
{
#ifdef _M_X64
    ctx.rip = address;
#else
    ctx.eip = address;
#endif
}

}
