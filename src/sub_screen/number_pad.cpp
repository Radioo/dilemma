#include "sub_screen/number_pad.h"

#include <algorithm>
#include <array>
#include <format>

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t digit_count = 10;
constexpr std::size_t layout_count = 16;
constexpr std::size_t first_random_layout = 2;
constexpr int empty_place = 11;

constexpr std::array<std::array<int, digit_count>, layout_count> layouts{{
    {7, 8, 9, 4, 5, 6, 1, 2, 3, 0},
    {7, 8, 9, 4, 5, 6, 1, 2, 3, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
    {1, 2, 3, 4, 5, 6, 7, 8, 9, 0},
    {0, 4, 7, 1, 5, 8, 2, 6, 9, 3},
    {1, 5, 8, 2, 6, 9, 3, 7, 0, 4},
    {2, 1, 0, 5, 4, 3, 8, 7, 6, 9},
    {3, 2, 1, 6, 5, 4, 9, 8, 7, 0},
    {6, 3, 0, 7, 4, 1, 8, 5, 2, 9},
    {7, 4, 1, 8, 5, 2, 9, 6, 3, 0},
    {3, 6, 9, 2, 5, 8, 1, 4, 7, 0},
    {4, 7, 0, 3, 6, 9, 2, 5, 8, 1},
    {9, 8, 7, 6, 5, 4, 3, 2, 1, 0},
    {0, 9, 8, 7, 6, 5, 4, 3, 2, 1},
    {7, 8, 9, 4, 5, 6, 1, 2, 3, 0},
    {8, 9, 0, 5, 6, 7, 2, 3, 4, 1},
}};

std::string key_path(int place)
{
    return std::format("tenkey_num/key_{:02}_usr", place);
}

void press(int number, Requests& requests)
{
    requests.emplace_back(number == erase_key ? Cue::erase : Cue::key);
    requests.emplace_back(PressKey{.key = number});
}

}

NumberPad::NumberPad(AssetLibrary& assets, unsigned seed)
    : m_assets(&assets), m_layer(assets.required_animation("tenkey"), Entrance::played), m_random(seed)
{
}

std::size_t NumberPad::random_layout()
{
    std::uniform_int_distribution<std::size_t> any(first_random_layout, layout_count - 1);
    std::size_t layout = any(m_random);
    while (layout == m_layout) {
        layout = any(m_random);
    }
    return layout;
}

void NumberPad::open(PadUse use)
{
    if (m_layer.wanted()) {
        return;
    }
    m_layout = use == PadUse::pin ? random_layout() : 0;
    m_layer.open();
    place_keys();
}

void NumberPad::place_keys()
{
    m_keys.clear();
    const std::array<int, digit_count>& layout = layouts[m_layout];
    for (std::size_t place = 0; place < layout.size(); ++place) {
        add_key(static_cast<int>(place), layout[place]);
    }
    add_key(double_zero_key, double_zero_key);
    MovieClip& clip = m_layer.clip();
    if (MovieClip* empty = clip.find(key_path(empty_place) + "/key_num_usr")) {
        empty->show(false);
    }
    if (MovieClip* put_away = clip.find(m_put_away.path())) {
        put_away->show(m_layout == 0);
    }
    m_erase.reset();
    m_put_away.reset();
    m_erase.set_lit_when_held(m_layout < first_random_layout);
}

void NumberPad::add_key(int place, int number)
{
    TouchButton button(key_path(place));
    button.set_lit_when_held(m_layout < first_random_layout);
    m_keys.push_back({.button = std::move(button), .number = number});
    const std::string image = number == double_zero_key ? "tenkey_num_00" : std::format("tenkey_num_{}", number);
    MovieClip* clip = m_layer.clip().find(key_path(place) + "/key_num_usr");
    if (clip != nullptr) {
        clip->set_pictures(m_assets->image(image));
    }
}

void NumberPad::close(Requests& requests)
{
    if (!m_layer.wanted()) {
        return;
    }
    m_layer.close();
    requests.emplace_back(Cue::close);
}

void NumberPad::update_buttons(Contacts contacts, Requests& requests)
{
    MovieClip& clip = m_layer.clip();
    for (Key& key : m_keys) {
        key.button.update(clip, contacts);
        if (key.button.pressed()) {
            press(key.number, requests);
        }
    }
    m_erase.update(clip, contacts);
    if (m_erase.pressed()) {
        press(erase_key, requests);
    }
    m_put_away.update(clip, contacts);
    if (m_put_away.pressed()) {
        close(requests);
    }
}

void NumberPad::update(Contacts contacts, Requests& requests)
{
    if (m_layer.ready()) {
        update_buttons(contacts, requests);
    }
    m_layer.update();
}

bool NumberPad::covers(Contacts contacts)
{
    if (m_layer.closed()) {
        return false;
    }
    return std::ranges::any_of(std::array{"tenkey_panel_usr", "tenkey_strage_usr"}, [&](const char* path) {
        const MovieClip* clip = m_layer.clip().find(path);
        const std::optional<Box> shape = touch_box(clip == nullptr ? std::nullopt : clip->world_bounds());
        return std::ranges::any_of(contacts, [&](const Contact& contact) { return contains(shape, contact.at); });
    });
}

}
