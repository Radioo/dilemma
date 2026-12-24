#include "sub_screen/asset_library.h"

#include "core/units.h"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <utility>

namespace dilemma::sub_screen {

namespace {

struct UvBox {
    float left = 0.0F;
    float top = 0.0F;
    float width = 1.0F;
    float height = 1.0F;
};

UvBox uv_box(const TextureSheet& sheet, const PixelRect& area)
{
    const auto width = static_cast<float>(sheet.width);
    const auto height = static_cast<float>(sheet.height);
    return {.left = static_cast<float>(area.left) / width,
        .top = static_cast<float>(area.top) / height,
        .width = static_cast<float>(area.width()) / width,
        .height = static_cast<float>(area.height()) / height};
}

Corners covering(const Corners& place, const Corners& picture)
{
    const ShapePoint& first = picture.front();
    const ShapePoint& last = picture.back();
    const float across = (place.back().x - place.front().x) / last.x;
    const float down = (place.back().y - place.front().y) / last.y;
    const float scale = std::max(across, down);
    const float unused_u = (1.0F - across / scale) * (last.u - first.u) * units::half;
    const float unused_v = (1.0F - down / scale) * (last.v - first.v) * units::half;
    Corners corners = picture;
    for (std::size_t corner = 0; corner < corners.size(); ++corner) {
        ShapePoint& point = corners[corner];
        point.u += point.x > 0.0F ? -unused_u : unused_u;
        point.v += point.y > 0.0F ? -unused_v : unused_v;
        point.x = place[corner].x;
        point.y = place[corner].y;
    }
    return corners;
}

Corners centered(const Corners& place, const Corners& picture, float factor)
{
    const ShapePoint& size = picture.back();
    const float width = place.back().x - place.front().x;
    const float height = place.back().y - place.front().y;
    const float scale = std::min(width / size.x, height / size.y) * factor;
    const float left = place.front().x + (width - size.x * scale) * units::half;
    const float top = place.front().y + (height - size.y * scale) * units::half;
    Corners corners = without_edge_pixels(picture);
    for (ShapePoint& point : corners) {
        point.x = left + point.x * scale;
        point.y = top + point.y * scale;
    }
    return corners;
}

}

void AssetLibrary::add_package(IfsPackage package)
{
    TextureSheets textures = read_texture_sheets(package);
    for (TextureSheet& sheet : textures.sheets) {
        sheet.tint = m_panel_tint;
    }
    add_images("", std::move(textures));
    m_packages.push_back(std::move(package));
}

void AssetLibrary::add_images(std::string_view prefix, TextureSheets textures)
{
    const std::size_t first_sheet = m_textures.sheets.size();
    for (TextureSheet& sheet : textures.sheets) {
        m_textures.sheets.push_back(std::move(sheet));
    }
    for (const auto& [name, image] : textures.images) {
        m_textures.images.insert_or_assign(
            std::string(prefix) + name, SheetImage{.sheet = first_sheet + image.sheet, .area = image.area});
    }
}

std::size_t AssetLibrary::add_sheet(TextureSheet sheet)
{
    m_textures.sheets.push_back(std::move(sheet));
    return m_textures.sheets.size() - 1;
}

std::vector<TextureSheet> AssetLibrary::take_new_sheets()
{
    std::vector<TextureSheet> sheets;
    for (; m_taken_sheets < m_textures.sheets.size(); ++m_taken_sheets) {
        TextureSheet& sheet = m_textures.sheets[m_taken_sheets];
        sheets.push_back({.width = sheet.width,
            .height = sheet.height,
            .format = sheet.format,
            .pixels = std::exchange(sheet.pixels, {}),
            .tint = sheet.tint});
    }
    return sheets;
}

void AssetLibrary::set_image(const std::string& name, TextureSheet sheet, const PixelRect& area)
{
    const auto known = m_textures.images.find(name);
    if (known == m_textures.images.end()) {
        m_textures.images.emplace(name, SheetImage{.sheet = add_sheet(std::move(sheet)), .area = area});
        return;
    }
    const std::size_t place = known->second.sheet;
    known->second.area = area;
    TextureSheet& old = m_textures.sheets[place];
    if (place >= m_taken_sheets) {
        old = std::move(sheet);
        return;
    }
    old.width = sheet.width;
    old.height = sheet.height;
    old.format = sheet.format;
    m_changed_sheets.push_back({.place = place, .sheet = std::move(sheet)});
}

std::vector<ChangedSheet> AssetLibrary::take_changed_sheets()
{
    return std::exchange(m_changed_sheets, {});
}

void AssetLibrary::replace_image(std::string_view name, const Replacement& replacement)
{
    m_replacements.insert_or_assign(std::string(name), replacement);
}

const Replacement* AssetLibrary::replacement_of(std::string_view animation, std::string_view image) const
{
    auto found = m_replacements.find(std::format("{}/{}", animation, image));
    if (found == m_replacements.end()) {
        found = m_replacements.find(image);
    }
    return found == m_replacements.end() ? nullptr : &found->second;
}

const ImageParts* AssetLibrary::composition_of(std::string_view animation, std::string_view image) const
{
    auto found = m_compositions.find(std::format("{}/{}", animation, image));
    if (found == m_compositions.end()) {
        found = m_compositions.find(image);
    }
    return found == m_compositions.end() ? nullptr : &found->second;
}

const Animation* AssetLibrary::animation(std::string_view name)
{
    auto found = m_animations.find(name);
    if (found == m_animations.end()) {
        found = m_animations.emplace(name, read_animation(name)).first;
    }
    return found->second.get();
}

const Animation& AssetLibrary::required_animation(std::string_view name)
{
    const Animation* found = animation(name);
    if (found == nullptr) {
        throw std::runtime_error(std::format("the sub screen files have no animation {}", name));
    }
    return *found;
}

void AssetLibrary::compose_image(std::string_view name, ImageParts parts)
{
    m_compositions.insert_or_assign(std::string(name), std::move(parts));
}

Pictures AssetLibrary::composed(const ImageParts& parts) const
{
    Pictures pictures;
    for (const ImagePart& part : parts) {
        if (const std::optional<Picture> source = sheet_picture(part.image)) {
            pictures.push_back(placed_part(*source, part));
        }
    }
    return pictures;
}

Pictures AssetLibrary::image(std::string_view name) const
{
    const auto composition = m_compositions.find(name);
    if (composition != m_compositions.end()) {
        return composed(composition->second);
    }
    const std::optional<Picture> picture = sheet_picture(name);
    return picture ? Pictures{*picture} : Pictures{};
}

std::optional<Picture> AssetLibrary::sheet_picture(std::string_view name) const
{
    const auto found = m_textures.images.find(name);
    if (found == m_textures.images.end()) {
        return std::nullopt;
    }
    const SheetImage& image = found->second;
    const UvBox uv = uv_box(m_textures.sheets[image.sheet], image.area);
    const auto width = static_cast<float>(image.area.width());
    const auto height = static_cast<float>(image.area.height());
    const float right = uv.left + uv.width;
    const float bottom = uv.top + uv.height;
    return Picture{.corners{{{0.0F, 0.0F, uv.left, uv.top}, {width, 0.0F, right, uv.top},
                       {0.0F, height, uv.left, bottom}, {width, height, right, bottom}}},
        .sheet = image.sheet};
}

Picture AssetLibrary::replaced_picture(const MeshShape& shape, const Replacement& replacement) const
{
    const std::optional<Picture> picture = sheet_picture(replacement.image);
    if (!picture) {
        return {.color = {}};
    }
    Picture placed = *picture;
    placed.corners = replacement.fit == Fit::cover ? covering(shape.corners, picture->corners)
                                                   : centered(shape.corners, picture->corners, replacement.scale);
    for (ShapePoint& corner : placed.corners) {
        corner.y -= replacement.rise;
    }
    if (replacement.turned) {
        for (std::size_t corner = 0; corner < placed.corners.size() / 2; ++corner) {
            ShapePoint& first = placed.corners[corner];
            ShapePoint& last = placed.corners[placed.corners.size() - 1 - corner];
            std::swap(first.u, last.u);
            std::swap(first.v, last.v);
        }
    }
    return placed;
}

Pictures AssetLibrary::pictures_of(std::string_view animation, const MeshShape& shape) const
{
    if (const ImageParts* composition = composition_of(animation, shape.image)) {
        return composed(*composition);
    }
    if (const Replacement* replacement = replacement_of(animation, shape.image)) {
        return {replaced_picture(shape, *replacement)};
    }
    Picture picture{.corners = shape.corners, .color = shape.color};
    const auto found = m_textures.images.find(shape.image);
    if (found == m_textures.images.end()) {
        if (!shape.image.empty()) {
            picture.color.back() = 0.0F;
        }
        return {picture};
    }
    picture.sheet = found->second.sheet;
    if (shape.image_relative) {
        const UvBox uv = uv_box(m_textures.sheets[found->second.sheet], found->second.area);
        for (ShapePoint& corner : picture.corners) {
            corner.u = uv.left + corner.u * uv.width;
            corner.v = uv.top + corner.v * uv.height;
        }
    }
    return {picture};
}

void AssetLibrary::add_shapes(const IfsPackage& package, std::string_view name, Animation& animation) const
{
    for (const std::uint16_t shape : animation.movie.shapes) {
        if (const auto mesh = package.find("geo", std::format("{}_shape{}", animation.movie.name, shape))) {
            animation.pictures.emplace(shape, pictures_of(name, read_mesh_shape(*mesh)));
        }
    }
}

std::unique_ptr<Animation> AssetLibrary::read_animation(std::string_view name) const
{
    for (const IfsPackage& package : m_packages) {
        if (const std::optional<std::span<const std::uint8_t>> file = package.find("afp", name)) {
            auto animation = std::make_unique<Animation>(Animation{.movie = read_movie(*file)});
            add_shapes(package, name, *animation);
            return animation;
        }
    }
    return nullptr;
}

}
