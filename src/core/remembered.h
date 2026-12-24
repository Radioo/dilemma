#pragma once

#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <utility>

namespace dilemma {

template <typename Key, typename Value> class Remembered {
public:
    template <typename Name> [[nodiscard]] std::optional<Value> find(const Name& name) const
    {
        const std::scoped_lock lock(m_mutex);
        const auto known = m_values.find(name);
        if (known == m_values.end()) {
            return std::nullopt;
        }
        return known->second;
    }

    void remember(Key key, Value value)
    {
        const std::scoped_lock lock(m_mutex);
        m_values.insert_or_assign(std::move(key), std::move(value));
    }

private:
    mutable std::mutex m_mutex;
    std::map<Key, Value, std::less<>> m_values;
};

}
