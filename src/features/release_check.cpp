#include "features/release_check.h"

#include "core/https_get.h"
#include "core/release_version.h"
#include "dilemma_version.h"
#include "hook/game_log.h"

#include <atomic>
#include <exception>
#include <format>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace dilemma::release_check {

namespace {

std::atomic<State> g_state = State::checking;
std::vector<Release> g_releases;

bool find_releases()
{
    const std::optional<std::string> answer
        = https_get({.host = L"api.github.com", .path = L"/repos/Radioo/dilemma/releases?per_page=100"});
    if (!answer) {
        return false;
    }
    std::optional<std::vector<Release>> releases
        = newer_releases(*answer, parse_release_version(version).value_or(ReleaseVersion{}));
    if (!releases) {
        return false;
    }
    g_releases = std::move(*releases);
    return true;
}

void check() noexcept
{
    try {
        const bool found = find_releases();
        game_log::write(found ? std::format("updates: {} newer releases on GitHub", g_releases.size())
                              : "updates: GitHub did not answer with a release list");
        g_state = found ? State::finished : State::failed;
    } catch (const std::exception&) {
        g_state = State::failed;
    }
}

}

void start()
{
    std::thread(check).detach();
}

State state()
{
    return g_state;
}

std::span<const Release> found_releases()
{
    return state() == State::finished ? std::span<const Release>(g_releases) : std::span<const Release>{};
}

}
