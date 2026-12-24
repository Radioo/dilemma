#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace dilemma::s3v_file {

[[nodiscard]] std::optional<std::uint32_t> audio_size(std::span<const std::byte> file);

}
