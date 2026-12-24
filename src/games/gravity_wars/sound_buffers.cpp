#include "games/gravity_wars/sound_buffers.h"

#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstring>

namespace dilemma::gravity_wars::sound_buffers {

namespace {

constexpr PerEdition<std::uintptr_t> samples{.gravity_wars = 0x3E29DD0, .heavenly_haven = 0x3EBEDE8};

constexpr PerEdition<std::array<CodeSite, 4>> clear_calls{
    .gravity_wars{{
        {0x1B0A6C, {0xE8, 0xAF, 0xE6, 0x06, 0x00}},
        {0x1F1381, {0xE8, 0x9A, 0xDD, 0x02, 0x00}},
        {0x1F1391, {0xE8, 0x8A, 0xDD, 0x02, 0x00}},
        {0x1F13A1, {0xE8, 0x7A, 0xDD, 0x02, 0x00}},
    }},
    .heavenly_haven{{
        {0x1F3E0C, {0xE8, 0x6F, 0x86, 0x08, 0x00}},
        {0x250E61, {0xE8, 0x1A, 0xB6, 0x02, 0x00}},
        {0x250E71, {0xE8, 0x0A, 0xB6, 0x02, 0x00}},
        {0x250E81, {0xE8, 0xFA, 0xB5, 0x02, 0x00}},
    }},
};

constexpr PerEdition<std::array<CodeSite, 2>> size_known{
    .gravity_wars{{
        {0x1F2AD9, {0x89, 0x87, 0x64, 0x18, 0x00}},
        {0x1F1EDF, {0x89, 0x87, 0x64, 0x18, 0x00}},
    }},
    .heavenly_haven{{
        {0x2525B9, {0x89, 0x87, 0x7C, 0x19, 0x00}},
        {0x2519BF, {0x89, 0x87, 0x7C, 0x19, 0x00}},
    }},
};

std::size_t g_filled = 0;
std::array<safetyhook::MidHook, 2> g_size_known;

void on_size_known(safetyhook::Context& ctx)
{
    g_filled = std::max<std::size_t>(g_filled, ctx.eax);
}

void* __cdecl clear_filled_part(void* buffer, int value, std::size_t size)
{
    if (buffer == pointer_at(game::address(*samples))) {
        std::memset(buffer, value, std::min(g_filled, size));
        g_filled = 0;
    }
    return buffer;
}

}

std::uintptr_t samples_to_fill(std::uintptr_t, std::size_t size)
{
    g_filled = std::max(g_filled, size);
    return game::address(*samples);
}

bool install()
{
    const auto matches = [](const CodeSite& site) { return game::matches(site); };
    if (!std::ranges::all_of(*clear_calls, matches) || !std::ranges::all_of(*size_known, matches)) {
        return false;
    }
    std::ranges::transform(
        *size_known, g_size_known.begin(), [](const CodeSite& site) { return game::mid_hook_at(site, on_size_known); });
    return std::ranges::all_of(g_size_known, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); })
        && std::ranges::all_of(
            *clear_calls, [](const CodeSite& site) { return game::redirect_call(site, clear_filled_part); });
}

}
