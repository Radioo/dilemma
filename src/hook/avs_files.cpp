#include "hook/avs_files.h"

#include "core/memory.h"

#include <array>
#include <format>
#include <utility>

namespace dilemma::avs {

namespace {

constexpr int open_for_reading = 1;
constexpr int default_permissions = 0644;
constexpr Field<std::size_t> file_size{28};

}

std::string on_disk(std::string_view path)
{
    return std::format(".{}", path);
}

std::vector<std::byte> read_file(const FileCalls& calls, const std::string& path)
{
    const int file = calls.open.get()(path.c_str(), open_for_reading, default_permissions);
    if (file <= 0) {
        return {};
    }
    std::array<std::byte, status_buffer_size> status{};
    std::vector<std::byte> bytes;
    if (calls.fstat.get()(file, status.data())) {
        bytes.resize(file_size.get(address_of(status.data())));
    }
    const std::ptrdiff_t count = calls.read.get()(file, bytes.data(), bytes.size());
    calls.close.get()(file);
    return std::cmp_equal(count, bytes.size()) ? bytes : std::vector<std::byte>{};
}

}
