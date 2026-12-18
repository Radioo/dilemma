#pragma once

#include <optional>
#include <string>

namespace dilemma {

struct HttpsAddress {
    std::wstring host;
    std::wstring path;
};

[[nodiscard]] std::optional<std::string> https_get(const HttpsAddress& address);

}
