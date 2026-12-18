#include "core/release_version.h"

#include <charconv>
#include <system_error>

namespace dilemma {

namespace {

bool take_number(std::string_view& text, int& number)
{
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || number < 0) {
        return false;
    }
    text.remove_prefix(static_cast<std::size_t>(end - text.data()));
    return true;
}

bool take_dot(std::string_view& text)
{
    if (!text.starts_with('.')) {
        return false;
    }
    text.remove_prefix(1);
    return true;
}

}

std::optional<ReleaseVersion> parse_release_version(std::string_view text)
{
    if (text.starts_with('v')) {
        text.remove_prefix(1);
    }
    ReleaseVersion version;
    const bool read = take_number(text, version.major) && take_dot(text) && take_number(text, version.minor)
        && take_dot(text) && take_number(text, version.patch);
    if (!read || (!text.empty() && !text.starts_with('-'))) {
        return std::nullopt;
    }
    return version;
}

}
