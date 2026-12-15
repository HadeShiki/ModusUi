#pragma once

#include "../../Core/Object/BasicTypes.hpp"
#include "../RHI/Rhi.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace modusui::rendering::text {

struct FontId {
    int Value = -1;
    bool Valid() const { return Value >= 0; }
    bool operator==(const FontId&) const = default;
};

enum class TextAlignment { Left, Center, Right };

struct LayoutParams {
    FontId Font;
    float Size = 14.0f;
    float MaxWidth = 0.0f;
    TextAlignment Alignment = TextAlignment::Left;
    float LineHeight = 1.25f;
    float LetterSpacing = 0.0f;
    bool Wrap = true;
};

struct PositionedGlyph {
    UvRect Uv;
    Rect Bounds;
    int AtlasPage = -1;
    std::uint32_t Codepoint = 0;
    std::size_t StartByte = 0;
};

struct TextLine {
    std::vector<PositionedGlyph> Glyphs;
    float Width = 0.0f;
    float BaselineY = 0.0f;
    std::size_t StartByte = 0;
    std::size_t EndByte = 0;
};

struct TextLayout {
    std::vector<TextLine> Lines;
    float Width = 0.0f;
    float Height = 0.0f;
    float Ascent = 0.0f;
    float LineHeightPx = 0.0f;
    std::string Source;
};

class TextSystem {
public:
    TextSystem();
    ~TextSystem();
    TextSystem(const TextSystem&) = delete;
    TextSystem& operator=(const TextSystem&) = delete;

    bool IsInitialized() const;
    FontId LoadFont(const std::string& path);
    FontId LoadDefaultFont();
    FontId DefaultFont() const;
    void RegisterFont(const std::string& key, FontId font);
    FontId FindFont(const std::string& key) const;
    bool HasRegisteredFont(const std::string& key) const;
    std::size_t LoadedFontCount() const;

    std::shared_ptr<const TextLayout> Layout(std::string_view text, const LayoutParams& params);
    Size Measure(std::string_view text, FontId font, float sizePx);

    void SyncToDevice(rhi::RhiDevice& device);
    rhi::RhiTexture* GpuTexture(int page) const;
    void ClearCache();
    std::size_t CacheSize() const;
    int AtlasPageCount() const;

private:
    struct Impl;
    std::unique_ptr<Impl> P;
};

} // namespace modusui::rendering::text
