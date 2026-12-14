#include "games/booth/matching_wait.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::booth::matching_wait {

namespace {

constexpr CodeSite skip_pressed{0x5C88A, {0xC6, 0x05, 0x64, 0x89, 0x10}};
constexpr CodeSite skip_read{0x5C7DE, {0x80, 0x3D, 0x64, 0x89, 0x10}};
constexpr std::uintptr_t wait_step_end = 0x5C770;
constexpr CodeSite local_done_set{0x6ABBF, {0x88, 0x81, 0x70, 0x02, 0x00}};

enum class Holder {
    esi,
    ebx
};

struct DoneRead {
    CodeSite site;
    Holder holder;
    std::uintptr_t as_not_done;
};

constexpr std::array done_reads{
    DoneRead{{0x6B084, {0x80, 0xBE, 0x70, 0x02, 0x00}}, Holder::esi, 0x6B095},
    DoneRead{{0x6B1DE, {0x80, 0xBE, 0x70, 0x02, 0x00}}, Holder::esi, 0x6B210},
    DoneRead{{0x6B555, {0x80, 0xBE, 0x70, 0x02, 0x00}}, Holder::esi, 0x6B55E},
    DoneRead{{0x6B948, {0x80, 0xBB, 0x70, 0x02, 0x00}}, Holder::ebx, 0x6B973},
};

struct DoneSet {
    std::uintptr_t matching;
    std::uint64_t update;
};

safetyhook::MidHook g_skip_pressed_hook;
safetyhook::MidHook g_skip_read_hook;
safetyhook::MidHook g_local_done_set_hook;
std::array<safetyhook::MidHook, done_reads.size()> g_done_read_hooks;
std::optional<std::uint64_t> g_skip_pressed_update;
std::optional<DoneSet> g_done_set;

void on_skip_pressed(safetyhook::Context&)
{
    g_skip_pressed_update = frame_loop::updates();
}

void on_skip_read(safetyhook::Context& context)
{
    if (g_skip_pressed_update && machine_handover::later_in_same_frame(*g_skip_pressed_update, frame_loop::updates())) {
        context.eip = game::address(wait_step_end);
    }
}

void on_local_done_set(safetyhook::Context& context)
{
    g_done_set = DoneSet{context.ecx, frame_loop::updates()};
}

template <std::size_t Index> void on_done_read(safetyhook::Context& context)
{
    const DoneRead& read = done_reads[Index];
    const std::uintptr_t matching = read.holder == Holder::esi ? context.esi : context.ebx;
    if (g_done_set && g_done_set->matching == matching
        && machine_handover::later_in_same_frame(g_done_set->update, frame_loop::updates())) {
        context.eip = game::address(read.as_not_done);
    }
}

constexpr std::array<safetyhook::MidHookFn, done_reads.size()> done_read_handlers{
    on_done_read<0>, on_done_read<1>, on_done_read<2>, on_done_read<3>};

bool sites_match()
{
    constexpr std::array sites{skip_pressed, skip_read, local_done_set};
    return std::ranges::all_of(sites, [](const CodeSite& site) { return game::matches(site); })
        && std::ranges::all_of(done_reads, [](const DoneRead& read) { return game::matches(read.site); });
}

}

bool install()
{
    if (!sites_match()) {
        return false;
    }
    g_skip_pressed_hook = game::mid_hook_at(skip_pressed, on_skip_pressed);
    g_skip_read_hook = game::mid_hook_at(skip_read, on_skip_read);
    g_local_done_set_hook = game::mid_hook_at(local_done_set, on_local_done_set);
    bool installed = g_skip_pressed_hook && g_skip_read_hook && g_local_done_set_hook;
    for (std::size_t index = 0; index < done_reads.size(); ++index) {
        g_done_read_hooks[index] = game::mid_hook_at(done_reads[index].site, done_read_handlers[index]);
        installed = installed && g_done_read_hooks[index];
    }
    return installed;
}

}
