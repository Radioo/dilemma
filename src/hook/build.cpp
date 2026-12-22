#include "hook/build.h"

#include "core/memory.h"

#include <windows.h>

#include <array>

namespace dilemma {

namespace {

struct KnownBuild {
    std::uint32_t timestamp;
    Build build;
};

constexpr std::array known_builds{
    KnownBuild{0x517913B7, Build::booth},
    KnownBuild{0x543E7CCD, Build::infinite_infection},
    KnownBuild{0x58365CD4, Build::gravity_wars},
    KnownBuild{0x5C541C96, Build::heavenly_haven},
    KnownBuild{0x5FDADBEA, Build::vivid_wave},
};

}

std::uint32_t time_date_stamp(std::uintptr_t module)
{
    const auto dos = read<IMAGE_DOS_HEADER>(module);
    return read<IMAGE_NT_HEADERS>(module + static_cast<std::uintptr_t>(dos.e_lfanew)).FileHeader.TimeDateStamp;
}

std::optional<Build> identify_build(std::uintptr_t soundvoltex)
{
    const std::uint32_t timestamp = time_date_stamp(soundvoltex);
    for (const KnownBuild& known : known_builds) {
        if (known.timestamp == timestamp) {
            return known.build;
        }
    }
    return std::nullopt;
}

}
