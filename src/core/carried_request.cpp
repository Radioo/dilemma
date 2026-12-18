#include "core/carried_request.h"

#include <optional>
#include <utility>

namespace dilemma {

void CarriedRequest::carry(std::uint64_t update) noexcept
{
    m_due = update + 1;
}

bool CarriedRequest::take(std::uint64_t update) noexcept
{
    return std::exchange(m_due, std::nullopt) == update;
}

}
