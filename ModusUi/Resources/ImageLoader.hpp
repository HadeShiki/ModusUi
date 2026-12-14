#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace modusui {

struct ImageData {
    int Width = 0;
    int Height = 0;
    std::vector<std::uint8_t> Rgba;
};

std::optional<ImageData> LoadImageFile(const char* path);
std::optional<ImageData> LoadImageMemory(const unsigned char* data, int size);

} // namespace modusui
