#include "hook/game_log.h"

#include "hook/game_module.h"

#include <windows.h>

#include <atomic>
#include <mutex>
#include <vector>

namespace dilemma::game_log {

namespace {

using LogBodyMisc = void(__cdecl*)(const char* module, const char* format, ...);

constexpr const char* module_tag = "dilemma";
constexpr DWORD import_poll_ms = 10;

LogBodyMisc g_log = nullptr;
std::mutex g_mutex;
std::atomic<DWORD> g_game_thread = 0;
std::atomic<bool> g_has_pending = false;
std::vector<std::string> g_pending;

void emit(const std::string& line)
{
    if (g_log != nullptr) {
        g_log(module_tag, "%s", line.c_str());
    }
}

void emit_pending()
{
    for (const std::string& line : g_pending) {
        emit(line);
    }
    g_pending.clear();
    g_has_pending = false;
}

}

void attach(std::uintptr_t log_body_misc_import)
{
    const game::Global<std::uintptr_t> import{log_body_misc_import};
    while ((import.get() & IMAGE_ORDINAL_FLAG32) != 0) {
        Sleep(import_poll_ms);
    }
    g_log = reinterpret_cast<LogBodyMisc>(import.get());
}

void on_game_thread()
{
    g_game_thread = GetCurrentThreadId();
    if (g_has_pending) {
        const std::scoped_lock lock(g_mutex);
        emit_pending();
    }
}

void write(const std::string& line)
{
    const std::scoped_lock lock(g_mutex);
    if (GetCurrentThreadId() == g_game_thread) {
        emit_pending();
        emit(line);
        return;
    }
    g_pending.push_back(line);
    g_has_pending = true;
}

}
