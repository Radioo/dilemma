#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma {

class QpcWait {
public:
    QpcWait();

    [[nodiscard]] std::int64_t frequency() const;
    [[nodiscard]] static std::int64_t now();
    void until(std::int64_t target) const;

private:
    std::int64_t m_frequency = 1;
    HANDLE m_timer = nullptr;
};

}
