#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace dilemma {

template <typename Result> class LatestJob {
public:
    void ask(std::string_view name)
    {
        std::optional<Result> dropped;
        {
            const std::scoped_lock lock(m_mutex);
            if (m_state != State::none && m_name == name) {
                return;
            }
            m_name = name;
            m_state = State::asked;
            dropped = std::exchange(m_result, std::nullopt);
        }
        m_asked.notify_one();
    }

    [[nodiscard]] std::string wait_for_job()
    {
        std::unique_lock lock(m_mutex);
        m_asked.wait(lock, [this] { return m_state == State::asked; });
        m_state = State::working;
        return m_name;
    }

    void finish(std::string_view name, Result result)
    {
        const std::scoped_lock lock(m_mutex);
        if (m_state == State::working && m_name == name) {
            m_result = std::move(result);
            m_state = State::finished;
        }
    }

    [[nodiscard]] bool unfinished() const
    {
        const std::scoped_lock lock(m_mutex);
        return m_state == State::asked || m_state == State::working;
    }

    [[nodiscard]] std::optional<Result> take(std::string_view name)
    {
        const std::scoped_lock lock(m_mutex);
        if (m_state != State::finished || m_name != name) {
            return std::nullopt;
        }
        m_state = State::none;
        return std::exchange(m_result, std::nullopt);
    }

private:
    enum class State {
        none,
        asked,
        working,
        finished
    };

    mutable std::mutex m_mutex;
    std::condition_variable m_asked;
    State m_state = State::none;
    std::string m_name;
    std::optional<Result> m_result;
};

}
