#include "features/status_reads.h"

#include "core/units.h"
#include "features/frame_start_reads.h"

#include <safetyhook.hpp>

#include <intrin.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::status_reads {

namespace {

struct CreditConfirm {
    int result;
    int refused;
};

struct CreditStatus {
    int result;
    std::array<int, 2> counts;
};

struct NetworkStatus {
    int result;
    int state;
    int detail;
    int progress;
};

const Layout* g_layout = nullptr;
Updates g_updates = nullptr;
safetyhook::MidHook g_card_service_open_hook;
safetyhook::MidHook g_play_service_open_hook;
safetyhook::MidHook g_paseli_usable_hook;

CreditConfirmFn g_credit_confirm = nullptr;
CreditStatusFn g_credit_status = nullptr;
NetworkStatusFn g_network_status = nullptr;

FrameStartReads<bool> g_flag_reads;
FrameStartReads<CreditConfirm> g_credit_confirms;
FrameStartReads<CreditStatus> g_credit_statuses;
FrameStartReads<NetworkStatus> g_network_statuses;

void return_flag_of_the_frame(safetyhook::Context& ctx, bool flag, std::uintptr_t after)
{
    const auto caller = read<std::uintptr_t>(ctx.esp);
    const bool of_the_frame = g_flag_reads.at(caller, g_updates(), [flag] { return flag; });
    ctx.eax = (ctx.eax & ~units::low_byte_mask) | static_cast<std::uintptr_t>(of_the_frame);
    ctx.eip = game::address(after);
}

void return_flag_of_the_frame(safetyhook::Context& ctx, const Flag& flag)
{
    return_flag_of_the_frame(ctx, flag.value.get() != 0, flag.after_load);
}

void on_card_service_open(safetyhook::Context& ctx)
{
    return_flag_of_the_frame(ctx, g_layout->card_service_open);
}

void on_play_service_open(safetyhook::Context& ctx)
{
    return_flag_of_the_frame(ctx, g_layout->play_service_open);
}

void on_paseli_usable_result(safetyhook::Context& ctx)
{
    const bool usable = ctx.eax == 0;
    ctx.eax = 0;
    return_flag_of_the_frame(ctx, usable, g_layout->after_paseli_usable_result);
}

int __cdecl credit_confirm_of_the_frame(int slot, int credits, int* refused)
{
    const CreditConfirm confirm = g_credit_confirms.at(address_of(_ReturnAddress()), g_updates(), [&] {
        CreditConfirm read{.result = 0, .refused = *refused};
        read.result = g_credit_confirm(slot, credits, &read.refused);
        return read;
    });
    *refused = confirm.refused;
    return confirm.result;
}

int __cdecl credit_status_of_the_frame(int slot, int* counts)
{
    const CreditStatus status = g_credit_statuses.at(address_of(_ReturnAddress()), g_updates(), [&] {
        CreditStatus read{.result = 0, .counts{counts[0], counts[1]}};
        read.result = g_credit_status(slot, read.counts.data());
        return read;
    });
    counts[0] = status.counts[0];
    counts[1] = status.counts[1];
    return status.result;
}

int __cdecl network_status_of_the_frame(int* state, int* detail, int* progress)
{
    const NetworkStatus status = g_network_statuses.at(address_of(_ReturnAddress()), g_updates(), [&] {
        NetworkStatus read{.result = 0, .state = *state, .detail = *detail, .progress = *progress};
        read.result = g_network_status(&read.state, &read.detail, &read.progress);
        return read;
    });
    *state = status.state;
    *detail = status.detail;
    *progress = status.progress;
    return status.result;
}

bool all_sites_match(const Layout& layout)
{
    const std::array sites{layout.card_service_open.load, layout.play_service_open.load, layout.paseli_usable_result,
        layout.credit_confirm.call, layout.credit_status.call, layout.network_status.call};
    return std::ranges::all_of(sites, [](const CodeSite& site) { return game::matches(site); });
}

void read_the_ess_status_once_per_frame(const Layout& layout)
{
    g_credit_confirm = layout.credit_confirm.slot.get();
    g_credit_status = layout.credit_status.slot.get();
    g_network_status = layout.network_status.slot.get();
    game::replace_import(layout.credit_confirm.slot.address(), &credit_confirm_of_the_frame);
    game::replace_import(layout.credit_status.slot.address(), &credit_status_of_the_frame);
    game::replace_import(layout.network_status.slot.address(), &network_status_of_the_frame);
}

}

bool install(const Layout& layout, Updates updates)
{
    if (!all_sites_match(layout)) {
        return false;
    }
    g_layout = &layout;
    g_updates = updates;
    read_the_ess_status_once_per_frame(layout);
    g_card_service_open_hook = game::mid_hook_at(layout.card_service_open.load, on_card_service_open);
    g_play_service_open_hook = game::mid_hook_at(layout.play_service_open.load, on_play_service_open);
    g_paseli_usable_hook = game::mid_hook_at(layout.paseli_usable_result, on_paseli_usable_result);
    return g_card_service_open_hook && g_play_service_open_hook && g_paseli_usable_hook;
}

}
