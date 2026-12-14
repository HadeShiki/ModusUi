#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "ImageLoader.hpp"

namespace modusui {

std::optional<ImageData> LoadImageFile(const char* path) {
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, 4);
    if (pixels == nullptr) {
        return std::nullopt;
    }
    ImageData image;
    image.Width = width;
    image.Height = height;
    image.Rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
    stbi_image_free(pixels);
    return image;
}

std::optional<ImageData> LoadImageMemory(const unsigned char* data, int size) {
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
    if (pixels == nullptr) {
        return std::nullopt;
    }
    ImageData image;
    image.Width = width;
    image.Height = height;
    image.Rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
    stbi_image_free(pixels);
    return image;
}

} // namespace modusui
