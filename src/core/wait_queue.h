#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <utility>

namespace dilemma {

template <typename Item> class WaitQueue {
public:
    void add(Item item)
    {
        {
            const std::scoped_lock lock(m_mutex);
            m_items.push_back(std::move(item));
        }
        m_added.notify_one();
    }

    [[nodiscard]] Item wait_for_next()
    {
        std::unique_lock lock(m_mutex);
        m_added.wait(lock, [this] { return !m_items.empty(); });
        Item item = std::move(m_items.front());
        m_items.pop_front();
        return item;
    }

private:
    std::mutex m_mutex;
    std::condition_variable m_added;
    std::deque<Item> m_items;
};

}
