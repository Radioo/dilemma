#include "games/vivid_wave/song_previews.h"

#include "core/latest_job.h"
#include "core/memory.h"
#include "core/s3v_file.h"
#include "games/vivid_wave/avs.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_log.h"

#include <safetyhook.hpp>

#include <objbase.h>
#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::vivid_wave::song_previews {

namespace {

constexpr CodeSite preview_asked{0x4ACF13, {0xC7, 0x03, 0x01, 0x00, 0x00}};
constexpr CodeSite preview_due{0x4ACC64, {0x33, 0xFF, 0x83, 0x7B, 0x08}};
constexpr CodeSite file_read{0x63A06D, {0xE8, 0xEE, 0x01, 0x00, 0x00}};
constexpr CodeSite audio_decoded{0x6388CE, {0xE8, 0xFD, 0x50, 0xC3, 0xFF}};
constexpr std::uintptr_t nothing_due = 0x4ACC3F;
constexpr std::uintptr_t asked_path_on_stack = 0x20;

using Sound = std::shared_ptr<void>;

constexpr game::Function<Sound (*)(const std::byte*, std::uint32_t)> decode_audio{0x26D9D0};
constexpr game::Function<void (*)(std::uintptr_t, std::size_t)> make_byte_vector{0x1D8AE0};

namespace CPreviewPlayer {
constexpr Field<std::int32_t> frames_waited{0x10};
}

struct Preview {
    std::vector<std::byte> file;
    Sound sound;
};

struct HandedOver {
    std::uintptr_t file = 0;
    Sound sound;
};

LatestJob<Preview> g_job;
thread_local HandedOver g_handed_over;

Preview load(const std::string& path)
{
    Preview preview{.file = dilemma::avs::read_file(avs::files, path)};
    if (const std::optional<std::uint32_t> size = s3v_file::audio_size(preview.file)) {
        preview.sound = decode_audio.get()(preview.file.data(), *size);
    }
    return preview;
}

Preview load_or_leave_to_the_game(const std::string& path)
{
    try {
        return load(path);
    } catch (const std::exception& error) {
        game_log::write(std::format("music select: {} not loaded ahead, {}", path, error.what()));
        return {};
    }
}

int thread_main(void*)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
        return 1;
    }
    for (;;) {
        const std::string path = g_job.wait_for_job();
        g_job.finish(path, load_or_leave_to_the_game(path));
    }
}

void on_preview_asked(safetyhook::Context& ctx)
{
    static const int worker
        = avs::thread_create.get()(thread_main, nullptr, avs::worker_stack_size, avs::loader_priority);
    if (worker > 0) {
        g_job.ask(static_cast<const char*>(pointer_at(ctx.rsp + asked_path_on_stack)));
    }
}

void on_preview_due(safetyhook::Context& ctx)
{
    if (g_job.unfinished()) {
        CPreviewPlayer::frames_waited.set(ctx.rbx, static_cast<std::int32_t>(ctx.rcx));
        ctx.rip = game::address(nothing_due);
    }
}

void on_file_read(safetyhook::Context& ctx)
{
    std::optional<Preview> preview = g_job.take(static_cast<const char*>(pointer_at(ctx.rdx)));
    if (!preview || preview->sound == nullptr) {
        return;
    }
    make_byte_vector.get()(ctx.rcx, preview->file.size());
    g_handed_over = {.file = read<std::uintptr_t>(ctx.rcx), .sound = std::move(preview->sound)};
    std::memcpy(pointer_at(g_handed_over.file), preview->file.data(), preview->file.size());
    ctx.rip += code_site_size;
}

void on_audio_decoded(safetyhook::Context& ctx)
{
    if (g_handed_over.sound != nullptr && ctx.rdx == g_handed_over.file) {
        std::construct_at(static_cast<Sound*>(pointer_at(ctx.rcx)), std::move(g_handed_over.sound));
        ctx.rip += code_site_size;
    }
}

constexpr std::array hooks{
    CodeHook{preview_asked, on_preview_asked},
    CodeHook{preview_due, on_preview_due},
    CodeHook{file_read, on_file_read},
    CodeHook{audio_decoded, on_audio_decoded},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
