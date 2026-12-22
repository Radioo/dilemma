#pragma once

#include <cstdint>

namespace dilemma::gravity_wars {

enum class Edition : std::uint8_t {
    gravity_wars,
    heavenly_haven,
};

void run_on(Edition edition);
[[nodiscard]] Edition running_edition();

template <typename T> struct PerEdition {
    T gravity_wars;
    T heavenly_haven;

    [[nodiscard]] constexpr const T& of(Edition edition) const
    {
        return edition == Edition::heavenly_haven ? heavenly_haven : gravity_wars;
    }
    [[nodiscard]] const T& operator*() const { return of(running_edition()); }
    [[nodiscard]] const T* operator->() const { return &of(running_edition()); }
};

}
