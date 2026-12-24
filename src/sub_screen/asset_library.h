#pragma once

#include "sub_screen/ifs_package.h"
#include "sub_screen/mesh_shape.h"
#include "sub_screen/movie.h"
#include "sub_screen/picture.h"
#include "sub_screen/texture_sheet.h"

#include <cstddef>
#include <cstdint>
#include <flat_map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

struct Animation {
    Movie movie;
    std::flat_map<std::uint16_t, Pictures> pictures;
};

enum class Fit {
    inside,
    cover
};

struct Replacement {
    std::string image;
    Fit fit = Fit::inside;
    float scale = 1.0F;
    bool turned = false;
    float rise = 0.0F;
};

struct ChangedSheet {
    std::size_t place = 0;
    TextureSheet sheet;
};

class AssetLibrary {
public:
    explicit AssetLibrary(SheetTint panel_tint) : m_panel_tint(panel_tint) {}

    void add_package(IfsPackage package);
    void add_images(std::string_view prefix, TextureSheets textures);
    std::size_t add_sheet(TextureSheet sheet);
    void set_image(const std::string& name, TextureSheet sheet, const PixelRect& area);
    void replace_image(std::string_view name, const Replacement& replacement);
    void compose_image(std::string_view name, ImageParts parts);

    [[nodiscard]] const Animation* animation(std::string_view name);
    [[nodiscard]] const Animation& required_animation(std::string_view name);
    [[nodiscard]] Pictures image(std::string_view name) const;
    [[nodiscard]] std::vector<TextureSheet> take_new_sheets();
    [[nodiscard]] std::vector<ChangedSheet> take_changed_sheets();

private:
    [[nodiscard]] std::optional<Picture> sheet_picture(std::string_view name) const;
    [[nodiscard]] Pictures composed(const ImageParts& parts) const;
    [[nodiscard]] Picture replaced_picture(const MeshShape& shape, const Replacement& replacement) const;
    [[nodiscard]] const Replacement* replacement_of(std::string_view animation, std::string_view image) const;
    [[nodiscard]] const ImageParts* composition_of(std::string_view animation, std::string_view image) const;
    [[nodiscard]] Pictures pictures_of(std::string_view animation, const MeshShape& shape) const;
    void add_shapes(const IfsPackage& package, std::string_view name, Animation& animation) const;
    [[nodiscard]] std::unique_ptr<Animation> read_animation(std::string_view name) const;

    SheetTint m_panel_tint;
    std::vector<IfsPackage> m_packages;
    TextureSheets m_textures;
    std::size_t m_taken_sheets = 0;
    std::vector<ChangedSheet> m_changed_sheets;
    std::flat_map<std::string, Replacement, std::less<>> m_replacements;
    std::flat_map<std::string, ImageParts, std::less<>> m_compositions;
    std::flat_map<std::string, std::unique_ptr<Animation>, std::less<>> m_animations;
};

}
