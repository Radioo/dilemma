#include "support/afp_timeline.h"

#include "core/memory.h"

namespace dilemma::afp_timeline_support {

namespace {

constexpr std::uint32_t words_per_tag = 3;
constexpr std::uint32_t one_tag = 1U << 20;
constexpr std::uint32_t header_size = 20;

std::uintptr_t address(const auto& values)
{
    return address_of(values.data());
}

}

Timeline& Timeline::frame()
{
    m_frames.push_back(static_cast<std::uint32_t>(m_tags.size() / words_per_tag));
    return *this;
}

Timeline& Timeline::tag(std::uint32_t type, const Record& record)
{
    m_records.push_back(record.bytes());
    m_tags.insert(m_tags.end(), {static_cast<std::uintptr_t>(type) << 1, address(m_records.back()), 0});
    m_frames.back() += one_tag;
    return *this;
}

std::uintptr_t Timeline::descriptor()
{
    m_header = {0, static_cast<std::uint32_t>(m_frames.size()), 0, 0, header_size};
    m_header.insert(m_header.end(), m_frames.begin(), m_frames.end());
    m_descriptor = {.tags = address(m_tags), .header = address(m_header)};
    return address_of(&m_descriptor);
}

}
