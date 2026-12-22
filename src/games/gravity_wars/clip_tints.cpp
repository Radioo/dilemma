#include "games/gravity_wars/clip_tints.h"

#include "features/afp_frame_writes.h"
#include "games/gravity_wars/edition_hooks.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::gravity_wars::clip_tints {

namespace {

constexpr PerEdition<CodeSite> digit_tinted{
    .gravity_wars{0x1BE482, {0xD9, 0x44, 0x24, 0x34, 0xD9}},
    .heavenly_haven{0x2032E3, {0xD9, 0x44, 0x24, 0x34, 0xD9}},
};
constexpr PerEdition<CodeSite> digit_done{
    .gravity_wars{0x1BE48E, {0x83, 0xED, 0x04, 0x83, 0x6C}},
    .heavenly_haven{0x2032EF, {0x83, 0xED, 0x04, 0x83, 0x6C}},
};

void on_digit_tinted(safetyhook::Context&)
{
    afp_frame_writes::start_tinting();
}

void on_digit_done(safetyhook::Context&)
{
    afp_frame_writes::end_tinting();
}

constexpr std::array hooks{
    EditionHook{digit_tinted, on_digit_tinted},
    EditionHook{digit_done, on_digit_done},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return edition_hooks::install(hooks, g_hooks);
}

}
