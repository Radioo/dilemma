#include "dllmain.h"

#include "core/config.h"
#include "games/booth/install.h"
#include "games/infinite_infection/install.h"
#include "hook/build.h"
#include "hook/game_module.h"

#include <windows.h>

#include <array>
#include <filesystem>
#include <optional>

namespace {

using namespace dilemma;

std::filesystem::path module_path(HMODULE self)
{
    std::array<wchar_t, MAX_PATH> path{};
    GetModuleFileNameW(self, path.data(), static_cast<DWORD>(path.size()));
    return path.data();
}

DWORD WINAPI install(LPVOID self)
{
    const std::filesystem::path ini = module_path(static_cast<HMODULE>(self)).replace_extension(".ini");
    const std::uintptr_t soundvoltex = game::module_base(game::wait_for_module("soundvoltex.dll"));
    const std::optional<Build> build = identify_build(soundvoltex);
    if (!build) {
        return 0;
    }
    game::attach(soundvoltex);
    const Config config = load_config(ini);
    switch (*build) {
    case Build::booth:
        booth::install(config);
        break;
    case Build::infinite_infection:
        infinite_infection::install(config);
        break;
    }
    return 0;
}

}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        if (HANDLE thread = CreateThread(nullptr, 0, install, instance, 0, nullptr)) {
            CloseHandle(thread);
        }
    }
    return TRUE;
}
