#pragma once

#include "sub_screen/movie.h"

#include <cstdint>
#include <optional>
#include <span>

namespace dilemma::sub_screen {

struct Contact {
    std::uint32_t id = 0;
    Point at;
    bool down = true;
    bool began = false;
};

using Contacts = std::span<const Contact>;

[[nodiscard]] bool contains(const std::optional<Box>& area, const Point& point);
[[nodiscard]] std::optional<Box> touch_box(const std::optional<Box>& bounds);

enum class Touch {
    none,
    began,
    inside,
    outside,
    released,
    dropped
};

class TouchArea {
public:
    void update(const std::optional<Box>& area, Contacts contacts);
    void reset();

    [[nodiscard]] Touch touch() const { return m_touch; }
    [[nodiscard]] Touch previous() const { return m_previous; }
    [[nodiscard]] int updates_held() const { return m_updates_held; }
    [[nodiscard]] Point at() const { return m_at; }
    [[nodiscard]] Point previous_at() const { return m_previous_at; }
    [[nodiscard]] Point started_at() const { return m_started_at; }
    [[nodiscard]] bool held() const;

private:
    void follow(const std::optional<Box>& area, Contacts contacts);
    [[nodiscard]] Touch next_touch(const std::optional<Box>& area, const Contact* contact) const;

    Touch m_touch = Touch::none;
    Touch m_previous = Touch::none;
    std::optional<std::uint32_t> m_contact;
    Point m_at;
    Point m_previous_at;
    Point m_started_at;
    int m_updates_held = 0;
};

}
