#pragma once

#include "core/release_feed.h"

#include <span>

namespace dilemma::release_check {

enum class State {
    checking,
    finished,
    failed
};

void start();
[[nodiscard]] State state();
[[nodiscard]] std::span<const Release> found_releases();

}
