#include "features/song_previews.h"

#include "core/latest_job.h"
#include "core/memory.h"
#include "core/song_files.h"
#include "core/two_dx_file.h"
#include "core/wave_sound.h"
#include "features/known_files.h"
#include "hook/game_log.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <cstddef>
#include <cstring>
#include <exception>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::song_previews {

namespace {

constexpr std::size_t largest_file = 0x900000;
constexpr std::size_t largest_sound = 0x1800000;

using Decode = int(__fastcall*)(std::uintptr_t);

struct Preview {
    std::vector<std::byte> file;
    std::optional<WaveSound> sound;
};

Layout g_layout;
LatestJob<Preview> g_job;
safetyhook::InlineHook g_load_file;
thread_local const WaveSound* g_handed_over = nullptr;

Preview load(const std::string& path)
{
    Preview preview{.file = avs::read_file(g_layout.files, path)};
    const std::optional<std::span<std::byte>> wave = two_dx_file::only_wave(preview.file);
    if (wave && preview.file.size() <= largest_file) {
        preview.sound = decode_wave(*wave);
    }
    if (preview.sound && preview.sound->samples.size() > largest_sound) {
        preview.sound.reset();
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

void bring_jackets_into_file_cache(const std::string& preview)
{
    for (const std::string& jacket : known_files::starting_with(song_files::jackets_for_preview(preview))) {
        if (g_job.unfinished()) {
            return;
        }
        known_files::bring_into_file_cache(jacket);
    }
}

int thread_main(void*)
{
    for (;;) {
        const std::string path = g_job.wait_for_job();
        g_job.finish(path, load_or_leave_to_the_game(path));
        bring_jackets_into_file_cache(path);
    }
}

int __fastcall on_decode(std::uintptr_t slot)
{
    if (g_handed_over == nullptr) {
        return game::Function<Decode>{g_layout.decode}.get()(slot);
    }
    const WaveSound& sound = *g_handed_over;
    const std::size_t size = sound.samples.size();
    std::memcpy(pointer_at(g_layout.slot.samples_to_fill(slot, size)), sound.samples.data(), size);
    g_layout.slot.samples_size.set(slot, static_cast<std::uint32_t>(size));
    std::memcpy(pointer_at(slot + g_layout.slot.format), sound.format.data(), sound.format.size());
    return 0;
}

bool fill_slot_with(const Preview& preview)
{
    std::memcpy(pointer_at(game::address(g_layout.file_buffer)), preview.file.data(), preview.file.size());
    if (register_calls::eax_of_eax_call(game::address(g_layout.stop_slot), g_layout.preview_slot) != 0) {
        return false;
    }
    g_handed_over = &*preview.sound;
    const int failed = register_calls::eax_of_eax_call(game::address(g_layout.fill_slot), g_layout.preview_slot);
    g_handed_over = nullptr;
    return failed == 0;
}

bool __fastcall on_load_file(const char* path)
{
    const std::optional<Preview> preview = path == nullptr ? std::nullopt : g_job.take(path);
    if (!preview || !preview->sound) {
        return g_load_file.fastcall<bool>(path);
    }
    return fill_slot_with(*preview);
}

}

bool install(const Layout& layout)
{
    if (!game::matches(layout.load_file) || !game::matches(layout.decode_call)) {
        return false;
    }
    g_layout = layout;
    g_load_file = game::inline_hook_at(layout.load_file, on_load_file);
    return static_cast<bool>(g_load_file) && game::redirect_call(layout.decode_call, on_decode);
}

void ask(std::string_view path)
{
    static const int worker
        = g_layout.thread_create.get()(thread_main, nullptr, avs::worker_stack_size, avs::loader_priority);
    if (worker > 0) {
        g_job.ask(path);
    }
}

bool loading()
{
    return g_job.unfinished();
}

}
