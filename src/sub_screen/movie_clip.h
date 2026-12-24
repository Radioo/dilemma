#pragma once

#include "core/afp_math.h"
#include "sub_screen/asset_library.h"
#include "sub_screen/movie.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

struct Quad {
    Corners corners{};
    std::optional<std::size_t> sheet;
    afp_math::Channels color{};
    Paint paint = Paint::plain;
    std::optional<Box> clip;
};

using DrawList = std::vector<Quad>;

class MovieClip {
public:
    explicit MovieClip(const Animation& animation);
    MovieClip(MovieClip* parent, const Animation& animation, int start_frame);
    MovieClip(const MovieClip&) = delete;
    MovieClip(MovieClip&&) = delete;
    MovieClip& operator=(const MovieClip&) = delete;
    MovieClip& operator=(MovieClip&&) = delete;
    ~MovieClip() = default;

    void advance();
    void play() { m_playing = true; }
    void play_deep();
    void stop() { m_playing = false; }
    void go_to(int frame);
    bool go_to_and_play(std::string_view label);
    bool go_to_and_stop(std::string_view label);
    void go_to_deep(int frame);
    bool go_to_deep_and_play(std::string_view label);

    [[nodiscard]] int frame() const { return m_frame; }
    [[nodiscard]] std::optional<int> label_frame(std::string_view label) const;
    [[nodiscard]] bool stands_between(std::string_view first_label, std::string_view next_label) const;

    [[nodiscard]] MovieClip* find(std::string_view path);
    [[nodiscard]] std::vector<MovieClip*> find_all(std::string_view path);

    void show(bool visible) { m_visible = visible; }
    [[nodiscard]] bool visible() const { return m_visible; }
    void set_position(const Point& position);
    [[nodiscard]] Point position() const;
    [[nodiscard]] Point origin() const { return m_origin; }
    void set_color(const afp_math::Channels& color);
    void set_pictures(Pictures pictures);
    void load(const Animation& animation);

    [[nodiscard]] afp_math::Matrix world_matrix() const;
    [[nodiscard]] afp_math::Channels world_color() const;
    [[nodiscard]] Point world_position() const;
    [[nodiscard]] std::optional<Box> world_bounds() const;
    void draw(DrawList& list) const;

private:
    struct DrawState {
        afp_math::Matrix matrix = afp_math::identity;
        afp_math::Channels color{1.0F, 1.0F, 1.0F, 1.0F};
        std::uint8_t blend = 0;
        std::optional<Box> clip;
    };

    void set_source(std::uint16_t character);
    void set_clip(const Clip& clip);
    [[nodiscard]] bool takes_source(std::uint16_t character) const;
    void run_frame(int frame, int target);
    void run(const Commands& commands);
    void run_pending();
    void run_step(const Step& step, int frame, int target);
    void go_to_and_play(const GotoAndPlay& target);
    void add_child(const Placement& placement, int frame);
    void place(const Placement& placement, int frame);
    void apply(const Placement& placement);
    void reset_placing();
    [[nodiscard]] afp_math::Matrix own_matrix() const;
    void extend_bounds(const afp_math::Matrix& matrix, std::optional<Box>& bounds) const;
    void draw(DrawList& list, const DrawState& outer) const;

    MovieClip* m_parent = nullptr;
    const Animation* m_animation;
    const Clip* m_clip = nullptr;
    Pictures m_pictures;
    std::optional<std::uint16_t> m_character;
    std::string m_name;
    int m_frame = 0;
    int m_start_frame = 0;
    bool m_playing = true;
    bool m_visible = true;
    bool m_replayed = false;
    afp_math::Matrix m_matrix = afp_math::identity;
    afp_math::Channels m_color{1.0F, 1.0F, 1.0F, 1.0F};
    std::optional<afp_math::Channels> m_fixed_color;
    Point m_origin;
    std::uint8_t m_blend = 0;
    std::optional<Box> m_mask;
    Commands m_pending;
    std::map<std::uint16_t, std::unique_ptr<MovieClip>> m_children;
};

}
