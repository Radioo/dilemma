#include "sub_screen/ifs_package.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"
#include "sub_screen/file_bytes.h"
#include "sub_screen/kbin.h"

#include <windows.h>

#include <bcrypt.h>

#include <array>
#include <cctype>
#include <climits>
#include <format>
#include <fstream>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::uint32_t signature = 0x6CAD8F89;
constexpr std::size_t flags_field = 4;
constexpr std::size_t build_time_field = 8;
constexpr std::size_t data_offset_field = 16;
constexpr std::size_t header_size = 20;
constexpr std::size_t md5_size = 16;
constexpr std::uint16_t manifest_md5_flag = 0x2;
constexpr std::size_t file_size_field = 4;
constexpr std::size_t smallest_file_value = 8;

constexpr std::string_view escaped_characters = " $+-.:@~";

bool is_letter_or_digit(char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

struct Entry {
    std::string path;
    std::size_t at = 0;
    std::size_t size = 0;
};

void list_files(const kbin::Node& directory, const std::string& prefix, std::vector<Entry>& files)
{
    for (const kbin::Node& node : directory.children) {
        const std::string path = prefix + node.name;
        if (node.value.size() < smallest_file_value) {
            list_files(node, path + "/", files);
            continue;
        }
        const ByteView value(node.value);
        files.push_back({.path = path, .at = value.u32(0), .size = value.u32(file_size_field)});
    }
}

}

std::string escaped_ifs_name(std::string_view name)
{
    std::string escaped;
    if (!name.empty() && is_digit(name.front())) {
        escaped.push_back('_');
    }
    for (const char c : name) {
        const std::size_t special = escaped_characters.find(c);
        if (c == '_') {
            escaped.append("__");
        } else if (special != std::string_view::npos) {
            escaped.push_back('_');
            escaped.push_back(static_cast<char>('A' + special));
        } else if (is_letter_or_digit(c)) {
            escaped.push_back(c);
        }
    }
    return escaped;
}

std::string md5_text(std::string_view text)
{
    std::array<std::uint8_t, md5_size> digest{};
    std::vector<std::uint8_t> input(text.begin(), text.end());
    BCryptHash(BCRYPT_MD5_ALG_HANDLE, nullptr, 0, input.data(), static_cast<ULONG>(input.size()), digest.data(),
        static_cast<ULONG>(digest.size()));
    std::string digits;
    for (const std::uint8_t byte : digest) {
        std::format_to(std::back_inserter(digits), "{:02x}", byte);
    }
    return digits;
}

std::uint32_t ifs_build_time(const std::filesystem::path& file)
{
    std::ifstream input(file, std::ios::binary);
    input.seekg(build_time_field);
    std::uint32_t seconds = 0;
    for (std::size_t byte = 0; byte < sizeof(seconds); ++byte) {
        seconds = seconds << CHAR_BIT | static_cast<std::uint8_t>(input.get());
    }
    return input ? seconds : 0;
}

IfsPackage::IfsPackage(std::vector<std::uint8_t> bytes) : m_bytes(std::move(bytes))
{
    const ByteView all(m_bytes);
    if (all.u32(0) != signature) {
        throw BadData("not an IFS package");
    }
    const bool has_md5 = (all.u16(flags_field) & manifest_md5_flag) != 0;
    const std::size_t manifest_at = header_size + (has_md5 ? md5_size : 0);
    const std::size_t data_at = all.u32(data_offset_field);
    if (data_at < manifest_at) {
        throw BadData("the IFS manifest is missing");
    }
    std::vector<Entry> files;
    list_files(kbin::parse(all.bytes(manifest_at, data_at - manifest_at)), "", files);
    for (Entry& file : files) {
        const std::size_t at = data_at + file.at;
        if (at <= m_bytes.size() && file.size <= m_bytes.size() - at) {
            m_files.emplace(std::move(file.path), Extent{.at = at, .size = file.size});
        }
    }
}

IfsPackage IfsPackage::load(const std::filesystem::path& file)
{
    return IfsPackage(read_file(file));
}

std::optional<std::span<const std::uint8_t>> IfsPackage::find(std::string_view directory, std::string_view name) const
{
    const std::string prefix = directory.empty() ? std::string{} : std::string(directory) + "/";
    auto found = m_files.find(prefix + escaped_ifs_name(name));
    if (found == m_files.end()) {
        found = m_files.find(prefix + escaped_ifs_name(md5_text(name)));
    }
    if (found == m_files.end()) {
        return std::nullopt;
    }
    return std::span<const std::uint8_t>(m_bytes).subspan(found->second.at, found->second.size);
}

}
