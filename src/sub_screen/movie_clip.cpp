#include "sub_screen/movie_clip.h"

#include <algorithm>
#include <array>
#include <variant>

namespace dilemma::sub_screen {

namespace {

constexpr std::uint8_t last_plain_blend = 2;
constexpr std::uint8_t additive_blend = 8;

Point transformed(const afp_math::Matrix& matrix, float x, float y)
{
    using namespace afp_math::matrix_index;
    return {.x = matrix[a] * x + matrix[c] * y + matrix[tx], .y = matrix[b] * x + matrix[d] * y + matrix[ty]};
}

void extend(std::optional<Box>& bounds, const Point& point)
{
    if (!bounds) {
        bounds = Box{.left = point.x, .top = point.y, .right = point.x, .bottom = point.y};
        return;
    }
    bounds->left = std::min(bounds->left, point.x);
    bounds->top = std::min(bounds->top, point.y);
    bounds->right = std::max(bounds->right, point.x);
    bounds->bottom = std::max(bounds->bottom, point.y);
}

Box transformed(const afp_math::Matrix& matrix, const Box& box)
{
    std::optional<Box> bounds;
    for (const Point& corner : std::array<Point, 4>{
             {{box.left, box.top}, {box.right, box.top}, {box.left, box.bottom}, {box.right, box.bottom}}}) {
        extend(bounds, transformed(matrix, corner.x, corner.y));
    }
    return *bounds;
}

Box intersection(const Box& first, const Box& second)
{
    return {.left = std::max(first.left, second.left),
        .top = std::max(first.top, second.top),
        .right = std::min(first.right, second.right),
        .bottom = std::min(first.bottom, second.bottom)};
}

afp_math::Channels product(const afp_math::Channels& first, const afp_math::Channels& second)
{
    afp_math::Channels result{};
    std::ranges::transform(first, second, result.begin(), std::multiplies{});
    return result;
}

}

MovieClip::MovieClip(const Animation& animation) : MovieClip(nullptr, animation, 0)
{
    set_clip(animation.movie.root);
}

MovieClip::MovieClip(MovieClip* parent, const Animation& animation, int start_frame)
    : m_parent(parent), m_animation(&animation), m_start_frame(start_frame)
{
}

void MovieClip::advance()
{
    for (const auto& [depth, child] : m_children) {
        child->advance();
    }
    const int frames = m_clip == nullptr ? 0 : static_cast<int>(m_clip->frames.size());
    if (!m_playing || frames <= 1) {
        return;
    }
    if (m_frame + 1 >= frames) {
        go_to(0);
        return;
    }
    ++m_frame;
    run_frame(m_frame, m_frame);
    run_pending();
}

void MovieClip::go_to(int frame)
{
    if (m_clip == nullptr || frame == m_frame || frame < 0 || std::cmp_greater_equal(frame, m_clip->frames.size())) {
        return;
    }
    const bool back = frame < m_frame;
    const int first = back ? 0 : m_frame + 1;
    m_frame = frame;
    for (const auto& [depth, child] : m_children) {
        child->m_replayed = !back;
    }
    for (int each = first; each <= frame; ++each) {
        run_frame(each, frame);
    }
    if (back) {
        std::erase_if(m_children, [](const auto& child) { return !child.second->m_replayed; });
    }
    run_pending();
}

bool MovieClip::go_to_and_play(std::string_view label)
{
    const std::optional<int> frame = label_frame(label);
    if (!frame) {
        return false;
    }
    go_to(*frame);
    play();
    return true;
}

bool MovieClip::go_to_and_stop(std::string_view label)
{
    const std::optional<int> frame = label_frame(label);
    if (!frame) {
        return false;
    }
    go_to(*frame);
    stop();
    return true;
}

void MovieClip::go_to_deep(int frame)
{
    go_to(frame);
    for (const auto& [depth, child] : m_children) {
        const int frames = child->m_clip == nullptr ? 0 : static_cast<int>(child->m_clip->frames.size());
        if (frames > 1) {
            child->go_to_deep((m_frame - child->m_start_frame) % frames);
        }
    }
}

bool MovieClip::go_to_deep_and_play(std::string_view label)
{
    const std::optional<int> frame = label_frame(label);
    if (!frame) {
        return false;
    }
    go_to_deep(*frame);
    play_deep();
    return true;
}

void MovieClip::play_deep()
{
    play();
    for (const auto& [depth, child] : m_children) {
        child->play_deep();
    }
}

std::optional<int> MovieClip::label_frame(std::string_view label) const
{
    if (m_clip == nullptr) {
        return std::nullopt;
    }
    const auto found = m_clip->labels.find(label);
    return found == m_clip->labels.end() ? std::nullopt : std::optional(found->second);
}

bool MovieClip::stands_between(std::string_view first_label, std::string_view next_label) const
{
    const std::optional<int> first = label_frame(first_label);
    const std::optional<int> next = label_frame(next_label);
    return first && next && m_frame >= *first && m_frame < *next;
}

MovieClip* MovieClip::find(std::string_view path)
{
    const std::vector<MovieClip*> found = find_all(path);
    return found.empty() ? nullptr : found.front();
}

std::vector<MovieClip*> MovieClip::find_all(std::string_view path)
{
    const std::size_t separator = path.find('/');
    const std::string_view name = path.substr(0, separator);
    std::vector<MovieClip*> found;
    for (const auto& [depth, child] : m_children) {
        if (child->m_name != name) {
            continue;
        }
        if (separator != std::string_view::npos) {
            return child->find_all(path.substr(separator + 1));
        }
        found.push_back(child.get());
    }
    return found;
}

void MovieClip::set_position(const Point& position)
{
    m_matrix[afp_math::matrix_index::tx] = position.x;
    m_matrix[afp_math::matrix_index::ty] = position.y;
}

Point MovieClip::position() const
{
    return {.x = m_matrix[afp_math::matrix_index::tx], .y = m_matrix[afp_math::matrix_index::ty]};
}

void MovieClip::set_color(const afp_math::Channels& color)
{
    m_fixed_color = color;
}

void MovieClip::set_pictures(Pictures pictures)
{
    m_children.clear();
    m_clip = nullptr;
    m_character.reset();
    m_pictures = std::move(pictures);
}

void MovieClip::load(const Animation& animation)
{
    m_animation = &animation;
    m_character.reset();
    m_pictures.clear();
    set_clip(animation.movie.root);
}

void MovieClip::set_clip(const Clip& clip)
{
    m_children.clear();
    m_clip = &clip;
    m_frame = 0;
    if (!clip.frames.empty()) {
        run_frame(0, 0);
        run_pending();
    }
}

void MovieClip::set_source(std::uint16_t character)
{
    m_character = character;
    const auto sprite = m_animation->movie.sprites.find(character);
    if (sprite != m_animation->movie.sprites.end()) {
        m_pictures.clear();
        set_clip(sprite->second);
        return;
    }
    const auto pictures = m_animation->pictures.find(character);
    if (pictures != m_animation->pictures.end()) {
        m_pictures = pictures->second;
    }
}

bool MovieClip::takes_source(std::uint16_t character) const
{
    return m_character && m_clip == nullptr && !m_animation->movie.sprites.contains(character);
}

void MovieClip::run_step(const Step& step, int frame, int target)
{
    if (const auto* placement = std::get_if<Placement>(&step)) {
        if (std::cmp_greater(placement->end_frame, target)) {
            place(*placement, frame);
        }
    } else if (const auto* removal = std::get_if<Removal>(&step)) {
        m_children.erase(removal->depth);
    } else if (const auto* commands = std::get_if<Commands>(&step); commands != nullptr && frame == target) {
        m_pending.append_range(*commands);
    }
}

void MovieClip::run_frame(int frame, int target)
{
    for (const Step& step : m_clip->frames[static_cast<std::size_t>(frame)]) {
        run_step(step, frame, target);
    }
}

void MovieClip::run_pending()
{
    const Commands commands = std::exchange(m_pending, {});
    run(commands);
}

void MovieClip::run(const Commands& commands)
{
    for (const Command& command : commands) {
        if (const auto* target = std::get_if<GotoAndPlay>(&command)) {
            go_to_and_play(*target);
        } else if (const auto* mask = std::get_if<SetMask>(&command)) {
            m_mask = mask->area;
        } else {
            stop();
        }
    }
}

void MovieClip::go_to_and_play(const GotoAndPlay& target)
{
    if (!target.label.empty()) {
        go_to_and_play(target.label);
        return;
    }
    go_to(target.frame);
    play();
}

void MovieClip::add_child(const Placement& placement, int frame)
{
    auto child = std::make_unique<MovieClip>(this, *m_animation, frame);
    MovieClip& added = *child;
    m_children.insert_or_assign(placement.depth, std::move(child));
    added.m_name = placement.name;
    added.apply(placement);
    if (placement.character) {
        added.set_source(*placement.character);
    }
    added.run(placement.on_load);
    added.m_replayed = true;
}

void MovieClip::place(const Placement& placement, int frame)
{
    const auto found = m_children.find(placement.depth);
    if (found == m_children.end() || (!placement.update && found->second->m_start_frame > frame)) {
        if (!placement.update) {
            add_child(placement, frame);
        }
        return;
    }
    MovieClip& child = *found->second;
    if (!placement.update && child.m_start_frame < frame) {
        return;
    }
    if (!placement.update) {
        child.reset_placing();
    }
    if (placement.character && child.takes_source(*placement.character)) {
        child.set_source(*placement.character);
    }
    child.apply(placement);
    child.m_replayed = true;
}

void MovieClip::apply(const Placement& placement)
{
    m_matrix = placement.matrix.value_or(m_matrix);
    m_color = placement.color.value_or(m_color);
    m_origin = placement.origin.value_or(m_origin);
    m_blend = placement.blend.value_or(m_blend);
}

void MovieClip::reset_placing()
{
    m_matrix = afp_math::identity;
    m_color = {1.0F, 1.0F, 1.0F, 1.0F};
    m_blend = 0;
}

afp_math::Matrix MovieClip::own_matrix() const
{
    return afp_math::multiply(m_matrix, afp_math::translation(-m_origin.x, -m_origin.y));
}

afp_math::Matrix MovieClip::world_matrix() const
{
    return m_parent == nullptr ? own_matrix() : afp_math::multiply(m_parent->world_matrix(), own_matrix());
}

afp_math::Channels MovieClip::world_color() const
{
    const afp_math::Channels own = m_fixed_color.value_or(m_color);
    return m_parent == nullptr ? own : product(m_parent->world_color(), own);
}

Point MovieClip::world_position() const
{
    return transformed(world_matrix(), m_origin.x, m_origin.y);
}

std::optional<Box> MovieClip::world_bounds() const
{
    std::optional<Box> bounds;
    extend_bounds(world_matrix(), bounds);
    return bounds;
}

void MovieClip::extend_bounds(const afp_math::Matrix& matrix, std::optional<Box>& bounds) const
{
    if (!m_visible) {
        return;
    }
    for (const Picture& picture : m_pictures) {
        for (const ShapePoint& corner : picture.corners) {
            extend(bounds, transformed(matrix, corner.x, corner.y));
        }
    }
    for (const auto& [depth, child] : m_children) {
        child->extend_bounds(afp_math::multiply(matrix, child->own_matrix()), bounds);
    }
}

void MovieClip::draw(DrawList& list) const
{
    draw(list, {});
}

void MovieClip::draw(DrawList& list, const DrawState& outer) const
{
    DrawState state{.matrix = afp_math::multiply(outer.matrix, own_matrix()),
        .color = product(outer.color, m_fixed_color.value_or(m_color)),
        .blend = outer.blend > last_plain_blend ? outer.blend : m_blend,
        .clip = outer.clip};
    if (!m_visible || state.color.back() <= 0.0F) {
        return;
    }
    if (m_mask) {
        const Box mask = transformed(state.matrix, *m_mask);
        state.clip = state.clip ? intersection(*state.clip, mask) : mask;
    }
    for (const Picture& picture : m_pictures) {
        Quad quad{.corners = picture.corners,
            .sheet = picture.sheet,
            .color = product(state.color, picture.color),
            .paint = state.blend == additive_blend ? Paint::added : picture.paint,
            .clip = state.clip};
        for (ShapePoint& corner : quad.corners) {
            const Point placed = transformed(state.matrix, corner.x, corner.y);
            corner.x = placed.x;
            corner.y = placed.y;
        }
        list.push_back(quad);
    }
    for (const auto& [depth, child] : m_children) {
        child->draw(list, state);
    }
}

}
