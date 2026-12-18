#pragma once

#include "core/release_notes.h"
#include "core/release_version.h"

#include <optional>
#include <string>
#include <vector>

namespace dilemma {

struct Release {
    ReleaseVersion version;
    std::string date;
    std::vector<NoteLine> notes;
};

[[nodiscard]] std::optional<std::vector<Release>> newer_releases(
    const std::string& github_json, const ReleaseVersion& installed);

}
