#include "TextSystem.hpp"

#include "Utf8.hpp"
#include "../../Debug/Stats.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <unordered_map>

using modusui::text::DecodeNext;

namespace modusui::rendering::text {
namespace {

constexpr int ATLAS_SIZE = 1024;
constexpr int ATLAS_MAX_PAGES = 8;
constexpr int RASTER_SIZE = 64;

struct GlyphCacheEntry {
    int Page = -1;
    Rect UvPixels;
    float BearingX = 0.0f;
    float BearingY = 0.0f;
    float Advance = 0.0f;
    float Width = 0.0f;
    float Height = 0.0f;
    bool Empty = true;
};

struct AtlasPage {
    std::vector<unsigned char> Pixels = std::vector<unsigned char>(ATLAS_SIZE * ATLAS_SIZE, 0);
    int CursorX = 1;
    int CursorY = 1;
    int RowHeight = 0;
    rhi::RhiTexture* GpuTexture = nullptr;
    bool FullUploadDone = false;
    std::vector<Rect> DirtyRects;
};

struct FaceEntry {
    FT_Face Face = nullptr;
    std::string Path;
};

std::string MakeCacheKey(std::string_view text, const LayoutParams& params) {
    std::string key;
    key.reserve(text.size() + 64);
    auto append = [&key](const void* data, std::size_t size) {
        key.append(static_cast<const char*>(data), size);
    };
    append(&params.Font.Value, sizeof(int));
    append(&params.Size, sizeof(float));
    append(&params.MaxWidth, sizeof(float));
    append(&params.LineHeight, sizeof(float));
    append(&params.LetterSpacing, sizeof(float));
    const int alignment = static_cast<int>(params.Alignment);
    append(&alignment, sizeof(int));
    append(&params.Wrap, sizeof(bool));
    const std::size_t textSize = text.size();
    append(&textSize, sizeof(std::size_t));
    key.append(text);
    return key;
}

} // namespace

struct TextSystem::Impl {
    FT_Library Library = nullptr;
    std::vector<FaceEntry> Faces;
    std::vector<AtlasPage> Pages;
    std::unordered_map<std::string, GlyphCacheEntry> Glyphs;
    std::unordered_map<std::string, std::shared_ptr<const TextLayout>> Layouts;
    std::unordered_map<std::string, FontId> FontRegistry;
    FontId DefaultFont{};
    std::vector<int> FallbackFaces;

    int FindCoveringFace(FontId font, std::uint32_t codepoint) const {
        const int faceCount = static_cast<int>(Faces.size());
        if (faceCount == 0) {
            return -1;
        }
        const int startIndex =
            (font.Valid() && font.Value < faceCount) ? font.Value : 0;
        auto covers = [&](int index) {
            FT_Face candidate = Faces[static_cast<std::size_t>(index)].Face;
            return candidate != nullptr && FT_Get_Char_Index(candidate, codepoint) != 0;
        };
        if (covers(startIndex)) {
            return startIndex;
        }
        for (int index = 0; index < faceCount; ++index) {
            if (index != startIndex && covers(index)) {
                return index;
            }
        }
        return -1;
    }

    GlyphCacheEntry RasterizeGlyph(FontId font, std::uint32_t codepoint) {
        std::string glyphKey;
        glyphKey.append(reinterpret_cast<const char*>(&font.Value), sizeof(int));
        glyphKey.append(reinterpret_cast<const char*>(&codepoint), sizeof(std::uint32_t));
        auto cached = Glyphs.find(glyphKey);
        if (cached != Glyphs.end()) {
            return cached->second;
        }

        GlyphCacheEntry entry;
        FT_Face face = nullptr;
        const int coveringIndex = FindCoveringFace(font, codepoint);
        if (coveringIndex >= 0) {
            face = Faces[static_cast<std::size_t>(coveringIndex)].Face;
        } else if (!Faces.empty()) {
            const int fallbackIndex =
                (font.Valid() && font.Value < static_cast<int>(Faces.size())) ? font.Value : 0;
            face = Faces[static_cast<std::size_t>(fallbackIndex)].Face;
        }
        if (face != nullptr && FT_Load_Char(face, codepoint, FT_LOAD_RENDER) == 0) {
            entry.Empty = false;
            entry.Advance = static_cast<float>(face->glyph->advance.x) / 64.0f;
            entry.BearingX = static_cast<float>(face->glyph->bitmap_left);
            entry.BearingY = static_cast<float>(face->glyph->bitmap_top);
            entry.Width = static_cast<float>(face->glyph->bitmap.width);
            entry.Height = static_cast<float>(face->glyph->bitmap.rows);
            if (face->glyph->bitmap.width > 0 && face->glyph->bitmap.rows > 0) {
                const int w = static_cast<int>(face->glyph->bitmap.width);
                const int h = static_cast<int>(face->glyph->bitmap.rows);
                if (Pages.empty()) {
                    Pages.emplace_back();
                }
                int pageIndex = static_cast<int>(Pages.size()) - 1;
                AtlasPage& page = Pages[static_cast<std::size_t>(pageIndex)];
                if (page.CursorX + w + 2 > ATLAS_SIZE) {
                    page.CursorX = 1;
                    page.CursorY += page.RowHeight + 1;
                    page.RowHeight = 0;
                }
                if (page.CursorY + h + 2 > ATLAS_SIZE) {
                    if (static_cast<int>(Pages.size()) < ATLAS_MAX_PAGES) {
                        Pages.emplace_back();
                        pageIndex = static_cast<int>(Pages.size()) - 1;
                    }
                }
                AtlasPage& target = Pages[static_cast<std::size_t>(pageIndex)];
                const int x = target.CursorX;
                const int y = target.CursorY;
                const unsigned char* src = face->glyph->bitmap.buffer;
                const int pitch = face->glyph->bitmap.pitch;
                for (int row = 0; row < h; ++row) {
                    unsigned char* dst = target.Pixels.data() + (y + row) * ATLAS_SIZE + x;
                    const unsigned char* rowSrc = src + row * std::abs(pitch);
                    if (pitch < 0) {
                        rowSrc = src + (h - 1 - row) * pitch * -1;
                    }
                    std::memcpy(dst, rowSrc, static_cast<std::size_t>(w));
                }
                entry.Page = pageIndex;
                entry.UvPixels = {static_cast<float>(x), static_cast<float>(y),
                                  static_cast<float>(w), static_cast<float>(h)};
                target.CursorX += w + 1;
                target.RowHeight = std::max(target.RowHeight, h);
                target.DirtyRects.push_back({static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(w), static_cast<float>(h)});
            }
        }
        Glyphs.emplace(std::move(glyphKey), entry);
        return entry;
    }
};

TextSystem::TextSystem() : P(std::make_unique<Impl>()) {
    if (FT_Init_FreeType(&P->Library) != 0) {
        P->Library = nullptr;
    }
}

TextSystem::~TextSystem() {
    if (P == nullptr) {
        return;
    }
    for (auto& face : P->Faces) {
        if (face.Face != nullptr) {
            FT_Done_Face(face.Face);
        }
    }
    if (P->Library != nullptr) {
        FT_Done_FreeType(P->Library);
    }
}

bool TextSystem::IsInitialized() const { return P != nullptr && P->Library != nullptr; }

FontId TextSystem::LoadFont(const std::string& path) {
    if (!IsInitialized()) {
        return {};
    }
    for (int index = 0; index < static_cast<int>(P->Faces.size()); ++index) {
        if (P->Faces[static_cast<std::size_t>(index)].Path == path) {
            return FontId{index};
        }
    }
    FT_Face face = nullptr;
    if (FT_New_Face(P->Library, path.c_str(), 0, &face) != 0) {
        return {};
    }
    FT_Set_Pixel_Sizes(face, 0, RASTER_SIZE);
    P->Faces.push_back({face, path});
    FontId id{static_cast<int>(P->Faces.size()) - 1};
    if (!P->DefaultFont.Valid()) {
        P->DefaultFont = id;
    }
    return id;
}

FontId TextSystem::LoadDefaultFont() {
    if (P->DefaultFont.Valid()) {
        return P->DefaultFont;
    }
    const std::string fontsDir =
#if defined(_WIN32)
        "C:\\Windows\\Fonts\\";
#elif defined(__APPLE__)
        "/System/Library/Fonts/";
#else
        "/usr/share/fonts/";
#endif
    auto firstExisting = [&](const std::vector<std::string>& candidates) -> FontId {
        for (const auto& path : candidates) {
            if (std::filesystem::exists(path)) {
                FontId font = LoadFont(path);
                if (font.Valid()) {
                    return font;
                }
            }
        }
        return {};
    };

    std::vector<std::string> primaryCandidates;
    std::vector<std::string> boldCandidates;
    std::vector<std::string> mediumCandidates;
    std::vector<std::string> fallbackCandidates;
#if defined(_WIN32)
    primaryCandidates = {fontsDir + "segoeui.ttf", fontsDir + "arial.ttf"};
    boldCandidates = {fontsDir + "segoeuib.ttf", fontsDir + "arialbd.ttf"};
    mediumCandidates = {fontsDir + "seguisb.ttf"};
    fallbackCandidates = {
        fontsDir + "msyh.ttc", fontsDir + "msjh.ttc", fontsDir + "simsun.ttc",
        fontsDir + "mingliub.ttc", fontsDir + "YuGothR.ttc", fontsDir + "msgothic.ttc",
        fontsDir + "malgun.ttf", fontsDir + "tahoma.ttf", fontsDir + "angsana.ttc",
        fontsDir + "browalia.ttc", fontsDir + "cordia.ttc", fontsDir + "leelawad.ttf",
        fontsDir + "LeelawUI.ttf", fontsDir + "Nirmala.ttc", fontsDir + "gadugi.ttf",
        fontsDir + "ebrima.ttf", fontsDir + "mmrtext.ttf", fontsDir + "himalaya.ttf",
        fontsDir + "phagspa.ttf", fontsDir + "monbaiti.ttc", fontsDir + "seguisym.ttf",
        fontsDir + "sylfaen.ttf", fontsDir + "arial.ttf"};
#elif defined(__APPLE__)
    primaryCandidates = {fontsDir + "Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf",
                         fontsDir + "Helvetica.ttc"};
    boldCandidates = {fontsDir + "Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf"};
    mediumCandidates = {};
    fallbackCandidates = {
        fontsDir + "Hiragino Sans GB.ttc", fontsDir + "Songti.ttc",
        fontsDir + "AppleSDGothicNeo.ttc", fontsDir + "GeezaPro.ttc",
        fontsDir + "DevanagariMT.ttc", fontsDir + "Supplemental/Arial Unicode.ttf",
        fontsDir + "Supplemental/Tahoma.ttf", "/Library/Fonts/Arial Unicode.ttf",
        fontsDir + "NotoSansArabic-Regular.ttf", fontsDir + "NotoSansHebrew-Regular.ttf",
        fontsDir + "NotoSansDevanagari-Regular.ttf", fontsDir + "NotoSansThai-Regular.ttf"};
#else
    primaryCandidates = {fontsDir + "truetype/dejavu/DejaVuSans.ttf",
                         fontsDir + "TTF/DejaVuSans.ttf",
                         fontsDir + "truetype/liberation/LiberationSans-Regular.ttf"};
    boldCandidates = {fontsDir + "truetype/dejavu/DejaVuSans-Bold.ttf",
                      fontsDir + "truetype/liberation/LiberationSans-Bold.ttf"};
    mediumCandidates = {};
    fallbackCandidates = {
        fontsDir + "opentype/noto/NotoSansCJK-Regular.ttc",
        fontsDir + "truetype/noto/NotoSansCJK-Regular.ttc",
        fontsDir + "truetype/noto/NotoSansArabic-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansHebrew-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansDevanagari-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansThai-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansLao-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansMyanmar-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansKhmer-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansEthiopic-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansGeorgian-Regular.ttf",
        fontsDir + "truetype/noto/NotoSansArmenian-Regular.ttf",
        fontsDir + "truetype/wqy/wqy-zenhei.ttc",
        fontsDir + "truetype/takao-gothic/TakaoGothic.ttf",
        fontsDir + "truetype/nanum/NanumGothic.ttf",
        fontsDir + "truetype/dejavu/DejaVuSans.ttf",
        fontsDir + "truetype/liberation/LiberationSans-Regular.ttf"};
#endif

    FontId primary = firstExisting(primaryCandidates);
    if (!primary.Valid()) {
        return {};
    }
    P->DefaultFont = primary;
    for (const auto& path : fallbackCandidates) {
        if (std::filesystem::exists(path)) {
            FontId fallback = LoadFont(path);
            if (fallback.Valid() && fallback.Value != primary.Value) {
                P->FallbackFaces.push_back(fallback.Value);
            }
        }
    }
    FontId bold = firstExisting(boldCandidates);
    FontId medium = firstExisting(mediumCandidates);
    RegisterFont("sans", primary);
    RegisterFont("sans#Regular", primary);
    RegisterFont("sans#Medium", medium.Valid() ? medium : primary);
    RegisterFont("sans#Bold", bold.Valid() ? bold : primary);
    return primary;
}

FontId TextSystem::DefaultFont() const { return P->DefaultFont; }

void TextSystem::RegisterFont(const std::string& key, FontId font) {
    if (font.Valid()) {
        P->FontRegistry[key] = font;
    }
}

FontId TextSystem::FindFont(const std::string& key) const {
    auto exact = P->FontRegistry.find(key);
    if (exact != P->FontRegistry.end()) {
        return exact->second;
    }
    const std::size_t separator = key.rfind('#');
    if (separator != std::string::npos) {
        auto family = P->FontRegistry.find(key.substr(0, separator));
        if (family != P->FontRegistry.end()) {
            return family->second;
        }
    }
    return P->DefaultFont;
}

bool TextSystem::HasRegisteredFont(const std::string& key) const {
    return P->FontRegistry.find(key) != P->FontRegistry.end();
}

std::size_t TextSystem::LoadedFontCount() const { return P->Faces.size(); }

std::shared_ptr<const TextLayout> TextSystem::Layout(std::string_view text,
                                                     const LayoutParams& params) {
    std::string key = MakeCacheKey(text, params);
    auto cached = P->Layouts.find(key);
    if (cached != P->Layouts.end()) {
        debug::MutableStats().TextCacheHits += 1;
        return cached->second;
    }
    debug::MutableStats().TextCacheMisses += 1;

    auto layout = std::make_shared<TextLayout>();
    layout->Source.assign(text);
    const float scale = params.Size / static_cast<float>(RASTER_SIZE);
    const float lineHeightPx = params.Size * params.LineHeight;
    layout->LineHeightPx = lineHeightPx;

    FontId font = params.Font.Valid() ? params.Font : P->DefaultFont;
    float ascent = params.Size * 0.8f;
    if (font.Valid() && font.Value < static_cast<int>(P->Faces.size())) {
        FT_Face face = P->Faces[static_cast<std::size_t>(font.Value)].Face;
        if (face != nullptr) {
            ascent = static_cast<float>(face->ascender) / 64.0f * scale;
            if (ascent <= 0.0f) {
                ascent = params.Size * 0.8f;
            }
        }
    }
    layout->Ascent = ascent;

    auto glyphAdvance = [&](std::uint32_t cp) -> float {
        if (cp == ' ') {
            GlyphCacheEntry space = P->RasterizeGlyph(font, ' ');
            if (!space.Empty && space.Advance > 0.0f) {
                return space.Advance * scale;
            }
            return params.Size * 0.3f;
        }
        return P->RasterizeGlyph(font, cp).Advance * scale;
    };

    struct Word {
        std::string_view Text;
        float Width = 0.0f;
        std::size_t Start = 0;
        bool TrailingSpace = false;
    };

    std::vector<TextLine> lines;
    std::size_t offset = 0;
    while (offset <= text.size()) {
        const std::size_t newline = text.find('\n', offset);
        const std::size_t paragraphEnd = newline == std::string_view::npos ? text.size() : newline;
        const std::string_view paragraph = text.substr(offset, paragraphEnd - offset);

        std::vector<Word> words;
        std::size_t cursor = 0;
        while (cursor < paragraph.size()) {
            while (cursor < paragraph.size() && paragraph[cursor] == ' ') {
                ++cursor;
            }
            if (cursor >= paragraph.size()) {
                break;
            }
            const std::size_t wordStart = cursor;
            while (cursor < paragraph.size() && paragraph[cursor] != ' ') {
                cursor = modusui::text::NextBoundary(paragraph, cursor);
            }
            Word word;
            word.Text = paragraph.substr(wordStart, cursor - wordStart);
            word.Start = offset + wordStart;
            word.TrailingSpace = cursor < paragraph.size();
            float width = 0.0f;
            std::size_t scan = 0;
            std::uint32_t cp = 0;
            std::size_t glyphCount = 0;
            while (DecodeNext(word.Text, scan, cp)) {
                width += glyphAdvance(cp);
                ++glyphCount;
            }
            if (glyphCount > 1) {
                width += params.LetterSpacing * static_cast<float>(glyphCount - 1);
            }
            if (word.TrailingSpace) {
                width += params.LetterSpacing + glyphAdvance(' ');
            }
            word.Width = width;
            words.push_back(word);
        }

        auto appendGlyphs = [&](TextLine& line, std::string_view segment, std::size_t baseByte,
                                float penX, float baselineY) {
            std::size_t scan = 0;
            std::uint32_t cp = 0;
            float x = penX;
            while (scan < segment.size()) {
                const std::size_t glyphStartInSegment = scan;
                if (!DecodeNext(segment, scan, cp)) {
                    break;
                }
                GlyphCacheEntry glyph = P->RasterizeGlyph(font, cp);
                if (cp != ' ' && !glyph.Empty && glyph.Page >= 0 && glyph.Width > 0.0f &&
                    glyph.Height > 0.0f) {
                    PositionedGlyph positioned;
                    const AtlasPage& page = P->Pages[static_cast<std::size_t>(glyph.Page)];
                    (void)page;
                    positioned.Uv = {glyph.UvPixels.X / ATLAS_SIZE, glyph.UvPixels.Y / ATLAS_SIZE,
                                     (glyph.UvPixels.X + glyph.UvPixels.W) / ATLAS_SIZE,
                                     (glyph.UvPixels.Y + glyph.UvPixels.H) / ATLAS_SIZE};
                    positioned.Bounds = {x + glyph.BearingX * scale,
                                         baselineY - glyph.BearingY * scale,
                                         glyph.Width * scale, glyph.Height * scale};
                    positioned.AtlasPage = glyph.Page;
                    positioned.Codepoint = cp;
                    positioned.StartByte = baseByte + glyphStartInSegment;
                    line.Glyphs.push_back(positioned);
                }
                x += glyphAdvance(cp);
                if (scan < segment.size()) {
                    x += params.LetterSpacing;
                }
            }
            return x;
        };

        auto finishLine = [&](TextLine& line, float baselineY) {
            line.BaselineY = baselineY;
            float startX = 0.0f;
            if (params.MaxWidth > 0.0f && params.Alignment == TextAlignment::Center) {
                startX = std::max(0.0f, (params.MaxWidth - line.Width) * 0.5f);
            } else if (params.MaxWidth > 0.0f && params.Alignment == TextAlignment::Right) {
                startX = std::max(0.0f, params.MaxWidth - line.Width);
            }
            if (startX != 0.0f) {
                for (auto& glyph : line.Glyphs) {
                    glyph.Bounds.X += startX;
                }
            }
            lines.push_back(std::move(line));
        };

        TextLine current;
        float currentWidth = 0.0f;
        auto baselineForLine = [&]() -> float {
            return static_cast<float>(lines.size()) * lineHeightPx + ascent;
        };
        auto flushCurrent = [&]() {
            current.Width = currentWidth;
            finishLine(current, baselineForLine());
            current = TextLine{};
            currentWidth = 0.0f;
        };

        for (const Word& word : words) {
            const bool exceeds =
                params.Wrap && params.MaxWidth > 0.0f && currentWidth > 0.0f &&
                currentWidth + word.Width > params.MaxWidth;
            if (exceeds) {
                flushCurrent();
            }
            if (params.Wrap && params.MaxWidth > 0.0f && word.Width > params.MaxWidth &&
                current.Glyphs.empty()) {
                std::string_view segment = word.Text;
                std::size_t segmentStart = 0;
                while (segmentStart < segment.size()) {
                    TextLine chunk;
                    float chunkWidth = 0.0f;
                    std::size_t scan = segmentStart;
                    std::size_t chunkEnd = segmentStart;
                    std::uint32_t cp = 0;
                    while (scan < segment.size()) {
                        std::size_t before = scan;
                        DecodeNext(segment, scan, cp);
                        const float advance = glyphAdvance(cp) + params.LetterSpacing;
                        if (chunkWidth > 0.0f && chunkWidth + advance > params.MaxWidth) {
                            scan = before;
                            chunkEnd = before;
                            break;
                        }
                        chunkWidth += advance;
                        chunkEnd = scan;
                    }
                    if (chunkWidth > 0.0f) {
                        chunkWidth -= params.LetterSpacing;
                    }
                    appendGlyphs(chunk, segment.substr(segmentStart, chunkEnd - segmentStart),
                                 word.Start + segmentStart, 0.0f, baselineForLine());
                    chunk.Width = chunkWidth;
                    finishLine(chunk, baselineForLine());
                    segmentStart = chunkEnd;
                }
                currentWidth = 0.0f;
                continue;
            }
            const float baseline = baselineForLine();
            if (current.Glyphs.empty() && currentWidth == 0.0f) {
                current.StartByte = word.Start;
            }
            appendGlyphs(current, word.Text, word.Start, currentWidth, baseline);
            currentWidth += word.Width;
            current.EndByte = word.Start + word.Text.size();
            if (static_cast<std::size_t>(lines.size()) == 0 && lines.empty() && current.StartByte == 0) {
            }
        }
        flushCurrent();

        if (newline == std::string_view::npos) {
            break;
        }
        offset = newline + 1;
        if (offset >= text.size()) {
            TextLine empty;
            empty.BaselineY = static_cast<float>(lines.size()) * lineHeightPx + ascent;
            lines.push_back(empty);
            break;
        }
    }

    if (lines.empty()) {
        TextLine empty;
        empty.BaselineY = ascent;
        lines.push_back(empty);
    }
    float maxWidth = 0.0f;
    for (const auto& line : lines) {
        maxWidth = std::max(maxWidth, line.Width);
    }
    layout->Lines = std::move(lines);
    layout->Width = maxWidth;
    layout->Height = static_cast<float>(layout->Lines.size()) * lineHeightPx;
    auto result = std::shared_ptr<const TextLayout>(std::move(layout));
    P->Layouts.emplace(std::move(key), result);
    return result;
}

Size TextSystem::Measure(std::string_view text, FontId font, float sizePx) {
    LayoutParams params;
    params.Font = font;
    params.Size = sizePx;
    params.MaxWidth = 0.0f;
    params.Wrap = false;
    auto layout = Layout(text, params);
    return {layout->Width, layout->Height};
}

void TextSystem::SyncToDevice(rhi::RhiDevice& device) {
    for (auto& page : P->Pages) {
        if (page.GpuTexture == nullptr) {
            rhi::TextureDesc desc;
            desc.Width = ATLAS_SIZE;
            desc.Height = ATLAS_SIZE;
            desc.Channels = 1;
            desc.Pixels = page.Pixels.data();
            page.GpuTexture = device.CreateTexture(desc);
            page.FullUploadDone = true;
            page.DirtyRects.clear();
            continue;
        }
        if (!page.FullUploadDone) {
            continue;
        }
        for (const Rect& rect : page.DirtyRects) {
            const int x = static_cast<int>(rect.X);
            const int y = static_cast<int>(rect.Y);
            const int w = static_cast<int>(rect.W);
            const int h = static_cast<int>(rect.H);
            std::vector<unsigned char> packed(static_cast<std::size_t>(w) * h);
            for (int row = 0; row < h; ++row) {
                const unsigned char* src =
                    page.Pixels.data() + (y + row) * ATLAS_SIZE + x;
                std::memcpy(packed.data() + static_cast<std::size_t>(row) * w, src,
                            static_cast<std::size_t>(w));
            }
            device.UpdateTextureRegion(page.GpuTexture, x, y, w, h, packed.data(), 1);
        }
        page.DirtyRects.clear();
    }
}

rhi::RhiTexture* TextSystem::GpuTexture(int page) const {
    if (page < 0 || page >= static_cast<int>(P->Pages.size())) {
        return nullptr;
    }
    return P->Pages[static_cast<std::size_t>(page)].GpuTexture;
}

void TextSystem::ClearCache() {
    P->Layouts.clear();
}

std::size_t TextSystem::CacheSize() const { return P->Layouts.size(); }
int TextSystem::AtlasPageCount() const { return static_cast<int>(P->Pages.size()); }

} // namespace modusui::rendering::text
