#include "core/release_feed.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <utility>

namespace dilemma {

namespace {

constexpr std::size_t iso_date_length = 10;

std::string text_of(const nlohmann::json& release, const char* key)
{
    const auto value = release.find(key);
    return value != release.end() && value->is_string() ? value->get<std::string>() : std::string{};
}

std::optional<Release> published_release(const nlohmann::json& release)
{
    const std::optional<ReleaseVersion> version = parse_release_version(release.at("tag_name").get<std::string>());
    if (!version || release.value("draft", false) || release.value("prerelease", false)) {
        return std::nullopt;
    }
    return Release{
        .version = *version,
        .date = text_of(release, "published_at").substr(0, iso_date_length),
        .notes = plain_note_lines(text_of(release, "body")),
    };
}

std::vector<Release> published_after(const nlohmann::json& entries, const ReleaseVersion& installed)
{
    std::vector<Release> releases;
    for (const nlohmann::json& entry : entries) {
        std::optional<Release> release = published_release(entry);
        if (release && release->version > installed) {
            releases.push_back(std::move(*release));
        }
    }
    std::ranges::sort(releases, std::greater{}, &Release::version);
    return releases;
}

}

std::optional<std::vector<Release>> newer_releases(const std::string& github_json, const ReleaseVersion& installed)
{
    try {
        const nlohmann::json answer = nlohmann::json::parse(github_json);
        if (!answer.is_array()) {
            return std::nullopt;
        }
        return published_after(answer, installed);
    } catch (const nlohmann::json::exception&) {
        return std::nullopt;
    }
}

}
