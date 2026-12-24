#include "sub_screen/search_page.h"

#include "sub_screen/song_search.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t row_count = 7;
constexpr std::size_t rows_in_view = 5;
constexpr const char* list_path = "search_fuda_list_usr";
constexpr const char* view_path = "fuda_list_mask_usr";
constexpr const char* info_path = "music_info_usr";
constexpr float drag_after = 20.0F;
constexpr afp_math::Channels invisible{1.0F, 1.0F, 1.0F, 0.0F};

constexpr float any_scale = 100.0F;
constexpr PictureRoom row_jacket{.width = 108.0F, .height = 108.0F, .most_scale = any_scale};
constexpr PictureRoom row_title{.width = 496.0F, .height = 40.0F};
constexpr PictureRoom row_artist{.width = 496.0F, .height = 34.0F};
constexpr PictureRoom info_jacket{.width = 300.0F, .height = 300.0F, .most_scale = any_scale};
constexpr PictureRoom info_title{.width = 750.0F, .height = 40.0F};
constexpr PictureRoom info_name{.width = 480.0F, .height = 34.0F};
constexpr int title_letters = 36;
constexpr int name_letters = 22;
constexpr float info_lift = 2.0F;
constexpr float level_gap = 14.0F;
constexpr BadgeArea row_levels{.middle = {.x = 813.0F, .y = 75.0F}, .columns = 2, .gap = level_gap};
constexpr PictureRoom row_level{.width = 200.0F, .height = 60.0F};
constexpr float row_level_scale = 0.8F;
constexpr Point info_levels{.x = 580.0F, .y = 300.0F};
constexpr PictureRoom info_level{.width = 200.0F, .height = 60.0F, .most_scale = 1.2F};
constexpr float info_level_gap = 22.0F;
constexpr float info_level_scale = 0.72F;

std::string row_path(std::size_t row)
{
    return std::format("{}/search_box_fuda_{:02}_usr", list_path, row + 1);
}

}

SearchPage::SearchPage(AssetLibrary& assets, Songs songs, TextSource& texts)
    : m_assets(&assets), m_texts(&texts), m_every_song(std::move(songs)),
      m_layer(assets.required_animation("page_music_search"), Entrance::played), m_keyboard(assets)
{
    for (std::size_t row = 0; row < row_count; ++row) {
        m_rows.emplace_back(row_path(row)).set_lit_when_held(false);
    }
}

void SearchPage::open(const SongChoice& choice, Requests& requests)
{
    if (m_layer.wanted()) {
        return;
    }
    m_layer.open();
    m_keyboard.open();
    if (MovieClip* view = m_layer.clip().find(view_path)) {
        view->set_color(invisible);
    }
    m_bar.start(m_layer.clip());
    take_songs(choice);
    requests.emplace_back(Cue::page_open);
}

void SearchPage::close(Requests& requests)
{
    if (m_layer.wanted()) {
        m_layer.close();
        m_keyboard.close();
        requests.emplace_back(Cue::close);
    }
}

void SearchPage::search()
{
    m_found = find_songs(m_songs, m_keyboard.words());
    m_scroll.reset();
    m_bar.set_ratio(0.0F);
    let_go();
    m_first_row = 0;
    m_selected_row.reset();
    m_chosen = nullptr;
    show_chosen();
    show_rows();
}

void SearchPage::let_go()
{
    m_list.reset();
    for (TouchButton& row : m_rows) {
        row.reset();
    }
}

void SearchPage::take_songs(const SongChoice& choice)
{
    m_choice = choice;
    m_songs = with_playable_charts(m_every_song, choice.playable);
    search();
}

void SearchPage::follow(const SongChoice& choice)
{
    if (choice == m_choice) {
        return;
    }
    if (choice.playable != m_choice.playable) {
        take_songs(choice);
        return;
    }
    m_choice = choice;
    show_chosen();
    show_rows();
}

void SearchPage::update_touches(Contacts contacts)
{
    m_bar.update(contacts);
    if (m_bar.dragged()) {
        let_go();
        return;
    }
    const MovieClip* list = m_layer.clip().find(list_path);
    m_list.update(touch_box(list == nullptr ? std::nullopt : list->world_bounds()), contacts);
    for (TouchButton& row : m_rows) {
        row.update(m_layer.clip(), contacts);
    }
}

void SearchPage::update_list(Contacts contacts)
{
    if (std::ranges::any_of(contacts, [&](const Contact& contact) { return m_keyboard.covers(contact.at); })) {
        let_go();
    } else {
        update_touches(contacts);
    }
    if (m_bar.dragged() && !m_keyboard.hidden() && m_keyboard.covers(m_bar.finger())) {
        m_bar.let_go();
    }
}

void SearchPage::move_list(int last)
{
    if (m_bar.dragged()) {
        m_scroll.put(static_cast<int>(static_cast<float>(last) * m_bar.ratio()));
        return;
    }
    if (last == 0) {
        return;
    }
    const float moved = std::round(m_list.at().y) - std::round(m_list.previous_at().y);
    m_scroll.update({.touch = m_list.touch(), .moved_down = static_cast<int>(moved)}, last);
    m_bar.set_ratio(static_cast<float>(m_scroll.position()) / static_cast<float>(last));
    if (m_list.held() && std::abs(m_list.started_at().y - m_list.at().y) > drag_after) {
        std::ranges::for_each(m_rows, &TouchButton::reset);
    }
}

void SearchPage::scroll()
{
    MovieClip* list = m_layer.clip().find(list_path);
    if (list == nullptr) {
        return;
    }
    const int row_frames = list->label_frame("max").value_or(1);
    move_list(row_frames * static_cast<int>(m_found.size() - std::min(m_found.size(), rows_in_view)));
    const auto first_row = static_cast<std::size_t>(m_scroll.position() / row_frames);
    if (first_row != m_first_row) {
        m_first_row = first_row;
        show_rows();
    }
    list->go_to(m_scroll.position() % row_frames);
    list->stop();
}

void SearchPage::take_choice(Requests& requests)
{
    const MovieClip* view = m_layer.clip().find(view_path);
    const std::optional<Box> seen = touch_box(view == nullptr ? std::nullopt : view->world_bounds());
    for (std::size_t row = 0; row < m_rows.size(); ++row) {
        const std::size_t position = m_first_row + row;
        if (!m_rows[row].clicked() || position >= m_found.size() || !contains(seen, m_rows[row].at())) {
            continue;
        }
        m_selected_row = position;
        m_chosen = &m_songs[m_found[position]];
        show_chosen();
        requests.emplace_back(Cue::choose);
        requests.emplace_back(ChooseSong{.id = m_chosen->id});
    }
}

void SearchPage::light_rows()
{
    for (std::size_t row = 0; row < m_rows.size(); ++row) {
        if (MovieClip* clip = m_layer.clip().find(m_rows[row].path())) {
            clip->go_to_and_stop(m_selected_row == m_first_row + row ? "touch" : "release");
        }
    }
}

void SearchPage::show_image(const std::string& path, const std::string& image, const PictureRoom& room)
{
    if (MovieClip* clip = m_layer.clip().find(path)) {
        clip->set_pictures(fitted(m_assets->image(image), clip->origin(), room));
    }
}

void SearchPage::show_name(const std::string& path, const Name& name, const NameRoom& room)
{
    if (!name.image.empty()) {
        show_image(path, name.image, room.room);
        return;
    }
    if (MovieClip* clip = m_layer.clip().find(path)) {
        const Text text = m_texts->text({.face = Face::words, .size = room.letter_size}, name.words);
        const Point middle = clip->origin();
        clip->set_pictures(
            fitted(written(text, room.room.width), {.x = middle.x, .y = middle.y - room.lift}, room.room));
    }
}

void SearchPage::show_levels(const std::string& group, const Song& song, const LevelRoom& levels)
{
    std::vector<Pictures> badges;
    BadgeSize largest;
    for (const std::optional<Chart>& chart : song.charts) {
        if (chart) {
            badges.push_back(m_assets->image(chart->level_image));
            const Box half = bounds_of(fitted(badges.back(), {}, levels.badge));
            largest.width = std::max(largest.width, (half.right + half.right) * levels.slot_scale);
            largest.height = std::max(largest.height, (half.bottom + half.bottom) * levels.slot_scale);
        }
    }
    std::vector<Point> places = badge_places(badges.size(), largest, levels.area);
    badges.resize(most_charts);
    places.resize(most_charts);
    for (std::size_t each = 0; each < most_charts; ++each) {
        if (MovieClip* slot = m_layer.clip().find(std::format("{}/level_{:02}_usr", group, each + 1))) {
            const Point at = slot->position();
            const Point center{.x = slot->origin().x + (places[each].x - at.x) / levels.slot_scale,
                .y = slot->origin().y + (places[each].y - at.y) / levels.slot_scale};
            slot->set_pictures(fitted(std::move(badges[each]), center, levels.badge));
        }
    }
}

void SearchPage::show_row(std::size_t row)
{
    const std::string path = row_path(row);
    MovieClip* clip = m_layer.clip().find(path);
    const std::size_t position = m_first_row + row;
    if (clip == nullptr) {
        return;
    }
    clip->show(position < m_found.size());
    if (position >= m_found.size()) {
        return;
    }
    const Song& song = m_songs[m_found[position]];
    const Chart* chart = nearest_chart(song, m_choice.difficulty);
    show_name(path + "/title_usr", {song.title_image, song.title}, {row_title, title_letters});
    show_name(path + "/artist_usr", {song.artist_image, song.artist}, {row_artist, name_letters});
    show_image(path + "/jacket_usr", chart == nullptr ? blank_jacket_image : chart->jacket_image, row_jacket);
    show_levels(path, song, {.area = row_levels, .badge = row_level, .slot_scale = row_level_scale});
}

void SearchPage::show_rows()
{
    for (std::size_t row = 0; row < m_rows.size(); ++row) {
        show_row(row);
    }
}

void SearchPage::show_chosen()
{
    const std::string info = info_path;
    const Song song = m_chosen == nullptr ? Song{} : *m_chosen;
    const Chart* nearest = nearest_chart(song, m_choice.difficulty);
    const Chart chart = nearest == nullptr ? Chart{.jacket_image = blank_jacket_image} : *nearest;
    show_name(info + "/title_usr", {song.title_image, song.title}, {info_title, title_letters, info_lift});
    show_name(info + "/artist_usr", {song.artist_image, song.artist}, {info_name, name_letters, info_lift});
    show_name(info + "/effector_usr", {chart.effector_image, chart.effector}, {info_name, name_letters, info_lift});
    show_name(
        info + "/illustrator_usr", {chart.illustrator_image, chart.illustrator}, {info_name, name_letters, info_lift});
    m_large_jacket.choose(chart.large_jacket);
    show_image(info + "/jacket_usr", m_large_jacket.shown_image(chart.jacket_image), info_jacket);
    const auto levels = static_cast<std::size_t>(std::ranges::count_if(song.charts, &std::optional<Chart>::has_value));
    show_levels(info, song,
        {.area = {.middle = info_levels, .columns = std::max<std::size_t>(levels, 1), .gap = info_level_gap},
            .badge = info_level,
            .slot_scale = info_level_scale});
}

void SearchPage::update(Contacts contacts, const SongChoice& choice, Requests& requests)
{
    if (closed()) {
        return;
    }
    follow(choice);
    const bool open = ready();
    m_keyboard.update(open ? contacts : Contacts{}, requests);
    if (open) {
        update_list(contacts);
        if (m_keyboard.changed()) {
            search();
        }
        m_bar.show(m_layer.clip(), static_cast<int>(m_found.size()), static_cast<int>(rows_in_view));
        scroll();
        take_choice(requests);
        light_rows();
    }
    if (m_large_jacket.arrives(*m_assets)) {
        show_chosen();
    }
    m_layer.update();
}

void SearchPage::draw(DrawList& list, TextSource& texts)
{
    m_layer.draw(list);
    m_keyboard.draw(list, texts, m_found.size());
}

}
