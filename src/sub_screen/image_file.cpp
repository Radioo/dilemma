#include "sub_screen/image_file.h"

#include "sub_screen/file_bytes.h"
#include "sub_screen/texture_package.h"

#include <utility>

namespace dilemma::sub_screen {

TextureSheets read_image_file(const std::filesystem::path& file)
{
    if (file.extension() == ".png") {
        return read_png_file(file);
    }
    return file.extension() == ".ifs" ? read_texture_sheets(IfsPackage::load(file))
                                      : read_texture_package(read_file(file));
}

void add_image_file(AssetLibrary& assets, const ImageFile& images)
{
    TextureSheets textures = read_image_file(images.file);
    for (TextureSheet& sheet : textures.sheets) {
        sheet.tint = images.tint;
    }
    assets.add_images(images.prefix, std::move(textures));
}

}
