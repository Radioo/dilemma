#include "features/freed_blocks.h"

#include "core/memory.h"

#include <safetyhook.hpp>

namespace dilemma::freed_blocks {

namespace {

using BlockSize = std::size_t(__cdecl*)(const void*);

safetyhook::InlineHook g_free_hook;
BlockSize g_block_size = nullptr;
Listener g_listener = nullptr;

void __cdecl free_reporting_block(void* block)
{
    if (block != nullptr) {
        g_listener(address_of(block), g_block_size(block));
    }
    g_free_hook.ccall<void>(block);
}

}

bool matches(const Layout& layout)
{
    return game::matches(layout.free) && game::matches(layout.block_size);
}

bool install(const Layout& layout, Listener listener)
{
    if (!matches(layout)) {
        return false;
    }
    g_block_size = function_at<BlockSize>(game::address(layout.block_size.rva));
    g_listener = listener;
    g_free_hook = game::inline_hook_at(layout.free, &free_reporting_block);
    return static_cast<bool>(g_free_hook);
}

}
