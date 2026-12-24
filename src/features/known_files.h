#pragma once

#include "core/memory.h"
#include "hook/avs_files.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::known_files {

struct Layout {
    avs::ThreadCreate thread_create;
    CodeSite existence_looked_up;
    std::uintptr_t lstat_import;
};

[[nodiscard]] std::vector<std::string> starting_with(std::string_view prefix);
void bring_into_file_cache(const std::string& path);
[[nodiscard]] bool install(const Layout& layout);

}
