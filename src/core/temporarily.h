#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma {

template <typename T> class Temporarily {
public:
    Temporarily(const Field<T>& field, std::uintptr_t object, const T& value)
        : m_field{field}, m_object{object}, m_before{field.get(object)}
    {
        field.set(object, value);
    }

    ~Temporarily() { m_field.set(m_object, m_before); }

    Temporarily(const Temporarily&) = delete;
    Temporarily& operator=(const Temporarily&) = delete;
    Temporarily(Temporarily&&) = delete;
    Temporarily& operator=(Temporarily&&) = delete;

private:
    Field<T> m_field;
    std::uintptr_t m_object;
    T m_before;
};

}
