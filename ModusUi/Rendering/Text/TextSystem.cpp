#include "TextSystem.hpp"

#include "Bidi.hpp"
#include "Utf8.hpp"
#include "../../Debug/Stats.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <hb.h>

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

struct ShapedGlyph {
    int FaceIndex = 0;
    unsigned GlyphId = 0;
    float Advance64 = 0.0f;
    float XOffset64 = 0.0f;
    float YOffset64 = 0.0f;
    std::size_t ClusterByte = 0;
    std::size_t ClusterByteLength = 0;
    std::uint32_t FirstCodepoint = 0;
    int Level = 0;
};

hb_bool_t HbNominalGlyph(hb_font_t*, void* data, hb_codepoint_t unicode, hb_codepoint_t* glyph,
                         void*) {
    FT_Face face = static_cast<FT_Face>(data);
    *glyph = FT_Get_Char_Index(face, unicode);
    return *glyph != 0;
}

hb_bool_t HbVariationGlyph(hb_font_t*, void*, hb_codepoint_t, hb_codepoint_t, hb_codepoint_t* glyph,
                           void*) {
    *glyph = 0;
    return false;
}

hb_position_t HbGlyphHAdvance(hb_font_t*, void* data, hb_codepoint_t glyph, void*) {
    FT_Face face = static_cast<FT_Face>(data);
    if (FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING) != 0) {
        return 0;
    }
    return static_cast<hb_position_t>(
        static_cast<long long>(face->glyph->advance.x) * RASTER_SIZE * 64 /
        face->units_per_EM);
}

hb_bool_t HbGlyphExtents(hb_font_t*, void* data, hb_codepoint_t glyph, hb_glyph_extents_t* extents,
                         void*) {
    FT_Face face = static_cast<FT_Face>(data);
    if (FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING) != 0) {
        return false;
    }
    const auto scaleDesign = [face](long long value) {
        return static_cast<hb_position_t>(value * RASTER_SIZE * 64 / face->units_per_EM);
    };
    extents->x_bearing = scaleDesign(face->glyph->metrics.horiBearingX);
    extents->y_bearing = scaleDesign(face->glyph->metrics.horiBearingY);
    extents->width = scaleDesign(face->glyph->metrics.width);
    extents->height = scaleDesign(face->glyph->metrics.height);
    return true;
}

hb_bool_t HbFontHExtents(hb_font_t*, void* data, hb_font_extents_t* extents, void*) {
    FT_Face face = static_cast<FT_Face>(data);
    const auto scaleDesign = [face](long long value) {
        return static_cast<hb_position_t>(value * RASTER_SIZE / face->units_per_EM);
    };
    extents->ascender = scaleDesign(face->ascender);
    extents->descender = scaleDesign(face->descender);
    extents->line_gap = scaleDesign(face->height - face->ascender + face->descender);
    return true;
}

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
    std::unordered_map<std::string, GlyphCacheEntry> GlyphIdCache;
    std::unordered_map<int, hb_font_t*> HarfBuzzFonts;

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

    GlyphCacheEntry LoadAndStoreGlyph(FT_Face face, unsigned glyphId) {
        GlyphCacheEntry entry;
        if (face == nullptr || FT_Load_Glyph(face, glyphId, FT_LOAD_RENDER) != 0) {
            return entry;
        }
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
        return entry;
    }

    GlyphCacheEntry RasterizeGlyph(FontId font, std::uint32_t codepoint) {
        std::string glyphKey;
        glyphKey.append(reinterpret_cast<const char*>(&font.Value), sizeof(int));
        glyphKey.append(reinterpret_cast<const char*>(&codepoint), sizeof(std::uint32_t));
        auto cached = Glyphs.find(glyphKey);
        if (cached != Glyphs.end()) {
            return cached->second;
        }

        FT_Face face = nullptr;
        const int coveringIndex = FindCoveringFace(font, codepoint);
        if (coveringIndex >= 0) {
            face = Faces[static_cast<std::size_t>(coveringIndex)].Face;
        } else if (!Faces.empty()) {
            const int fallbackIndex =
                (font.Valid() && font.Value < static_cast<int>(Faces.size())) ? font.Value : 0;
            face = Faces[static_cast<std::size_t>(fallbackIndex)].Face;
        }
        GlyphCacheEntry entry;
        if (face != nullptr) {
            entry = LoadAndStoreGlyph(face, FT_Get_Char_Index(face, codepoint));
        }
        Glyphs.emplace(std::move(glyphKey), entry);
        return entry;
    }

    GlyphCacheEntry RasterizeGlyphById(int faceIndex, unsigned glyphId) {
        std::string glyphKey;
        glyphKey.append(reinterpret_cast<const char*>(&faceIndex), sizeof(int));
        glyphKey.append(reinterpret_cast<const char*>(&glyphId), sizeof(unsigned));
        auto cached = GlyphIdCache.find(glyphKey);
        if (cached != GlyphIdCache.end()) {
            return cached->second;
        }
        FT_Face face = nullptr;
        if (faceIndex >= 0 && faceIndex < static_cast<int>(Faces.size())) {
            face = Faces[static_cast<std::size_t>(faceIndex)].Face;
        }
        GlyphCacheEntry entry = LoadAndStoreGlyph(face, glyphId);
        GlyphIdCache.emplace(std::move(glyphKey), entry);
        return entry;
    }

    hb_font_t* GetHarfBuzzFont(int faceIndex) {
        auto found = HarfBuzzFonts.find(faceIndex);
        if (found != HarfBuzzFonts.end()) {
            return found->second;
        }
        if (faceIndex < 0 || faceIndex >= static_cast<int>(Faces.size())) {
            return nullptr;
        }
        FT_Face face = Faces[static_cast<std::size_t>(faceIndex)].Face;
        if (face == nullptr) {
            return nullptr;
        }
        hb_font_funcs_t* funcs = hb_font_funcs_create();
        hb_font_funcs_set_nominal_glyph_func(funcs, HbNominalGlyph, nullptr, nullptr);
        hb_font_funcs_set_variation_glyph_func(funcs, HbVariationGlyph, nullptr, nullptr);
        hb_font_funcs_set_glyph_h_advance_func(funcs, HbGlyphHAdvance, nullptr, nullptr);
        hb_font_funcs_set_glyph_extents_func(funcs, HbGlyphExtents, nullptr, nullptr);
        hb_font_funcs_set_font_h_extents_func(funcs, HbFontHExtents, nullptr, nullptr);
        hb_face_t* hbFace = hb_face_create(nullptr, 0);
        hb_face_set_upem(hbFace, static_cast<unsigned>(face->units_per_EM));
        hb_font_t* font = hb_font_create(hbFace);
        hb_face_destroy(hbFace);
        hb_font_set_funcs(font, funcs, face, nullptr);
        hb_font_funcs_destroy(funcs);
        hb_font_set_scale(font, RASTER_SIZE * 64, RASTER_SIZE * 64);
        HarfBuzzFonts[faceIndex] = font;
        return font;
    }

    std::vector<ShapedGlyph> ShapeParagraph(std::string_view paragraph, std::size_t byteBase,
                                            FontId font) {
        std::vector<ShapedGlyph> result;
        if (Faces.empty() || paragraph.empty()) {
            return result;
        }
        struct DecodedCp {
            std::uint32_t Codepoint;
            std::size_t ByteStart;
            std::size_t ByteLength;
        };
        std::vector<DecodedCp> cps;
        cps.reserve(paragraph.size());
        std::vector<char32_t> text32;
        text32.reserve(paragraph.size());
        std::size_t decodeIndex = 0;
        std::uint32_t codepoint = 0;
        while (decodeIndex < paragraph.size()) {
            const std::size_t start = decodeIndex;
            DecodeNext(paragraph, decodeIndex, codepoint);
            cps.push_back({codepoint, start, decodeIndex - start});
            text32.push_back(static_cast<char32_t>(codepoint));
        }
        const std::vector<int> levels =
            ComputeEmbeddingLevels(std::span<const char32_t>(text32.data(), text32.size()));
        const int primaryFace =
            (font.Valid() && font.Value < static_cast<int>(Faces.size())) ? font.Value : 0;
        hb_unicode_funcs_t* unicodeFuncs = hb_unicode_funcs_get_default();
        auto isCombiningMark = [&unicodeFuncs](std::uint32_t cp) {
            const hb_unicode_general_category_t category =
                hb_unicode_general_category(unicodeFuncs, cp);
            return category == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK ||
                   category == HB_UNICODE_GENERAL_CATEGORY_ENCLOSING_MARK;
        };
        std::vector<int> faceOf(cps.size(), primaryFace);
        for (std::size_t i = 0; i < cps.size(); ++i) {
            const std::uint32_t cp = cps[i].Codepoint;
            if (i > 0 && (cp == ' ' || cp == 0x200C || cp == 0x200D || isCombiningMark(cp))) {
                faceOf[i] = faceOf[i - 1];
            } else if (cp != ' ') {
                const int covering = FindCoveringFace(font, cp);
                faceOf[i] = covering >= 0 ? covering : primaryFace;
            }
        }

        std::size_t runStart = 0;
        while (runStart < cps.size()) {
            const int faceIndex = faceOf[runStart];
            const bool rtl = levels[runStart] % 2 != 0;
            std::size_t runEnd = runStart + 1;
            while (runEnd < cps.size() && faceOf[runEnd] == faceIndex &&
                   ((levels[runEnd] % 2 != 0) == rtl)) {
                ++runEnd;
            }
            const std::size_t byteStart = cps[runStart].ByteStart;
            const std::size_t byteEnd =
                cps[runEnd - 1].ByteStart + cps[runEnd - 1].ByteLength;
            bool shaped = false;
            hb_font_t* hbFont = GetHarfBuzzFont(faceIndex);
            if (hbFont != nullptr) {
                hb_buffer_t* buffer = hb_buffer_create();
                hb_buffer_add_utf8(buffer, paragraph.data() + byteStart,
                                   static_cast<int>(byteEnd - byteStart), 0,
                                   static_cast<int>(byteEnd - byteStart));
                hb_buffer_guess_segment_properties(buffer);
                hb_buffer_set_direction(buffer, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
                hb_shape(hbFont, buffer, nullptr, 0);
                unsigned glyphCount = 0;
                hb_glyph_info_t* infos = hb_buffer_get_glyph_infos(buffer, &glyphCount);
                hb_glyph_position_t* positions = hb_buffer_get_glyph_positions(buffer, &glyphCount);
                if (glyphCount > 0) {
                    shaped = true;
                    std::vector<std::size_t> clusterLocals;
                    clusterLocals.reserve(glyphCount);
                    for (unsigned k = 0; k < glyphCount; ++k) {
                        clusterLocals.push_back(byteStart + infos[k].cluster);
                    }
                    std::vector<std::size_t> uniqueClusters = clusterLocals;
                    std::sort(uniqueClusters.begin(), uniqueClusters.end());
                    uniqueClusters.erase(std::unique(uniqueClusters.begin(), uniqueClusters.end()),
                                         uniqueClusters.end());
                    std::vector<ShapedGlyph> runGlyphs;
                    runGlyphs.reserve(glyphCount);
                    for (unsigned k = 0; k < glyphCount; ++k) {
                        const std::size_t clusterLocal = byteStart + infos[k].cluster;
                        const auto cpIt = std::lower_bound(
                            cps.begin(), cps.end(), clusterLocal,
                            [](const DecodedCp& decoded, std::size_t value) {
                                return decoded.ByteStart < value;
                            });
                        const std::size_t cpIndex =
                            cpIt != cps.end() && cpIt->ByteStart == clusterLocal
                                ? static_cast<std::size_t>(cpIt - cps.begin())
                                : runStart;
                        auto nextCluster = std::upper_bound(uniqueClusters.begin(),
                                                            uniqueClusters.end(), clusterLocal);
                        const std::size_t clusterEnd =
                            nextCluster != uniqueClusters.end() ? *nextCluster : byteEnd;
                        ShapedGlyph glyph;
                        glyph.FaceIndex = faceIndex;
                        glyph.GlyphId = infos[k].codepoint;
                        glyph.Advance64 = static_cast<float>(positions[k].x_advance) / 64.0f;
                        glyph.XOffset64 = static_cast<float>(positions[k].x_offset) / 64.0f;
                        glyph.YOffset64 = static_cast<float>(positions[k].y_offset) / 64.0f;
                        glyph.ClusterByte = byteBase + clusterLocal;
                        glyph.ClusterByteLength = clusterEnd - clusterLocal;
                        glyph.FirstCodepoint = cps[cpIndex].Codepoint;
                        glyph.Level = levels[cpIndex];
                        runGlyphs.push_back(glyph);
                    }
                    if (rtl) {
                        std::reverse(runGlyphs.begin(), runGlyphs.end());
                    }
                    result.insert(result.end(), runGlyphs.begin(), runGlyphs.end());
                }
                hb_buffer_destroy(buffer);
            }
            if (!shaped) {
                FT_Face face = Faces[static_cast<std::size_t>(faceIndex)].Face;
                for (std::size_t i = runStart; i < runEnd; ++i) {
                    ShapedGlyph glyph;
                    glyph.FaceIndex = faceIndex;
                    glyph.GlyphId =
                        face != nullptr ? FT_Get_Char_Index(face, cps[i].Codepoint) : 0;
                    glyph.Advance64 = RasterizeGlyphById(faceIndex, glyph.GlyphId).Advance;
                    glyph.ClusterByte = byteBase + cps[i].ByteStart;
                    glyph.ClusterByteLength = cps[i].ByteLength;
                    glyph.FirstCodepoint = cps[i].Codepoint;
                    glyph.Level = levels[i];
                    result.push_back(glyph);
                }
            }
            runStart = runEnd;
        }
        return result;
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
    for (auto& hbFont : P->HarfBuzzFonts) {
        hb_font_destroy(hbFont.second);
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

    struct PendingGlyph {
        PositionedGlyph Pos;
        float BearingX = 0.0f;
        float XOffset = 0.0f;
        float Advance = 0.0f;
        int Level = 0;
    };

    struct ShapedWord {
        float Width = 0.0f;
        std::size_t Start = 0;
        std::size_t End = 0;
        std::vector<ShapedGlyph> Glyphs;
    };

    std::vector<TextLine> lines;
    std::size_t offset = 0;
    while (offset <= text.size()) {
        const std::size_t newline = text.find('\n', offset);
        const std::size_t paragraphEnd = newline == std::string_view::npos ? text.size() : newline;
        const std::string_view paragraph = text.substr(offset, paragraphEnd - offset);

        const std::vector<ShapedGlyph> shapedGlyphs = P->ShapeParagraph(paragraph, offset, font);

        std::vector<ShapedWord> words;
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
            const std::size_t wordEnd = cursor;
            ShapedWord word;
            word.Start = offset + wordStart;
            word.End = offset + wordEnd;
            float width = 0.0f;
            for (const auto& glyph : shapedGlyphs) {
                if (glyph.ClusterByte >= word.Start && glyph.ClusterByte < word.End) {
                    word.Glyphs.push_back(glyph);
                    width += glyph.Advance64 * scale;
                }
            }
            if (word.Glyphs.empty()) {
                std::size_t scan = wordStart;
                std::uint32_t cp = 0;
                while (scan < wordEnd) {
                    DecodeNext(paragraph, scan, cp);
                    width += glyphAdvance(cp);
                }
            } else if (word.Glyphs.size() > 1) {
                width += params.LetterSpacing * static_cast<float>(word.Glyphs.size() - 1);
            }
            if (wordEnd < paragraph.size()) {
                float spaceAdvance = glyphAdvance(' ');
                for (const auto& glyph : shapedGlyphs) {
                    if (glyph.ClusterByte == offset + wordEnd && glyph.FirstCodepoint == ' ') {
                        spaceAdvance = glyph.Advance64 * scale;
                        break;
                    }
                }
                width += params.LetterSpacing + spaceAdvance;
            }
            word.Width = width;
            words.push_back(std::move(word));
        }

        auto appendShapedGlyphs = [&](std::vector<PendingGlyph>& pendings,
                                      const std::vector<ShapedGlyph>& glyphs, float baselineY) {
            for (const auto& glyph : glyphs) {
                unsigned glyphId = glyph.GlyphId;
                if (glyph.Level % 2 != 0 && glyph.ClusterByteLength > 0 &&
                    glyph.FaceIndex >= 0 &&
                    glyph.FaceIndex < static_cast<int>(P->Faces.size())) {
                    char32_t mirrorCp = 0;
                    if (GetMirroredCodepoint(static_cast<char32_t>(glyph.FirstCodepoint),
                                             mirrorCp) &&
                        mirrorCp != static_cast<char32_t>(glyph.FirstCodepoint)) {
                        FT_Face face = P->Faces[static_cast<std::size_t>(glyph.FaceIndex)].Face;
                        if (face != nullptr) {
                            const unsigned mirrorId = FT_Get_Char_Index(face, mirrorCp);
                            if (mirrorId != 0) {
                                glyphId = mirrorId;
                            }
                        }
                    }
                }
                const GlyphCacheEntry entry = P->RasterizeGlyphById(glyph.FaceIndex, glyphId);
                if (entry.Empty || entry.Page < 0 || entry.Width <= 0.0f ||
                    entry.Height <= 0.0f) {
                    continue;
                }
                PendingGlyph pending;
                pending.Pos.Uv = {entry.UvPixels.X / ATLAS_SIZE, entry.UvPixels.Y / ATLAS_SIZE,
                                  (entry.UvPixels.X + entry.UvPixels.W) / ATLAS_SIZE,
                                  (entry.UvPixels.Y + entry.UvPixels.H) / ATLAS_SIZE};
                pending.Pos.Bounds = {0.0f,
                                      baselineY - entry.BearingY * scale -
                                          glyph.YOffset64 * scale,
                                      entry.Width * scale, entry.Height * scale};
                pending.Pos.AtlasPage = entry.Page;
                pending.Pos.Codepoint = glyph.FirstCodepoint;
                pending.Pos.StartByte = glyph.ClusterByte;
                pending.BearingX = entry.BearingX;
                pending.XOffset = glyph.XOffset64;
                pending.Advance = glyph.Advance64 * scale;
                pending.Level = glyph.Level;
                pendings.push_back(pending);
            }
        };

        auto finishLine = [&](std::vector<PendingGlyph>& pendings, float width,
                              std::size_t startByte, std::size_t endByte, float baselineY) {
            TextLine line;
            line.Width = width;
            line.StartByte = startByte;
            line.EndByte = endByte;
            line.BaselineY = baselineY;
            if (!pendings.empty()) {
                int maxLevel = pendings[0].Level;
                int lowestOddLevel = maxLevel + 1;
                for (const auto& pending : pendings) {
                    maxLevel = std::max(maxLevel, pending.Level);
                    if (pending.Level % 2 != 0) {
                        lowestOddLevel = std::min(lowestOddLevel, pending.Level);
                    }
                }
                if (lowestOddLevel <= maxLevel) {
                    for (int level = maxLevel; level >= lowestOddLevel; --level) {
                        std::size_t runBegin = 0;
                        while (runBegin < pendings.size()) {
                            if (pendings[runBegin].Level < level) {
                                ++runBegin;
                                continue;
                            }
                            std::size_t runEnd = runBegin + 1;
                            while (runEnd < pendings.size() &&
                                   pendings[runEnd].Level >= level) {
                                ++runEnd;
                            }
                            std::reverse(pendings.begin() +
                                             static_cast<std::ptrdiff_t>(runBegin),
                                         pendings.begin() +
                                             static_cast<std::ptrdiff_t>(runEnd));
                            runBegin = runEnd;
                        }
                    }
                }
            }
            float startX = 0.0f;
            if (params.MaxWidth > 0.0f && params.Alignment == TextAlignment::Center) {
                startX = std::max(0.0f, (params.MaxWidth - line.Width) * 0.5f);
            } else if (params.MaxWidth > 0.0f && params.Alignment == TextAlignment::Right) {
                startX = std::max(0.0f, params.MaxWidth - line.Width);
            }
            float penX = startX;
            line.Glyphs.reserve(pendings.size());
            for (std::size_t i = 0; i < pendings.size(); ++i) {
                PendingGlyph& pending = pendings[i];
                pending.Pos.Bounds.X = penX + (pending.XOffset + pending.BearingX) * scale;
                penX += pending.Advance;
                if (i + 1 < pendings.size()) {
                    penX += params.LetterSpacing;
                }
                line.Glyphs.push_back(pending.Pos);
            }
            lines.push_back(std::move(line));
        };

        std::vector<PendingGlyph> currentPendings;
        float currentWidth = 0.0f;
        std::size_t currentStartByte = 0;
        std::size_t currentEndByte = 0;
        bool currentHasWord = false;
        auto baselineForLine = [&]() -> float {
            return static_cast<float>(lines.size()) * lineHeightPx + ascent;
        };
        auto flushCurrent = [&]() {
            finishLine(currentPendings, currentWidth, currentStartByte, currentEndByte,
                       baselineForLine());
            currentPendings.clear();
            currentWidth = 0.0f;
            currentStartByte = 0;
            currentEndByte = 0;
            currentHasWord = false;
        };

        for (const ShapedWord& word : words) {
            const bool exceeds =
                params.Wrap && params.MaxWidth > 0.0f && currentWidth > 0.0f &&
                currentWidth + word.Width > params.MaxWidth;
            if (exceeds) {
                flushCurrent();
            }
            if (params.Wrap && params.MaxWidth > 0.0f && word.Width > params.MaxWidth &&
                currentPendings.empty()) {
                if (word.Glyphs.empty()) {
                    flushCurrent();
                    currentWidth = 0.0f;
                    continue;
                }
                std::size_t chunkBegin = 0;
                while (chunkBegin < word.Glyphs.size()) {
                    float chunkWidth = 0.0f;
                    std::size_t chunkEnd = chunkBegin;
                    while (chunkEnd < word.Glyphs.size()) {
                        const ShapedGlyph& glyph = word.Glyphs[chunkEnd];
                        const float advance = glyph.Advance64 * scale + params.LetterSpacing;
                        const bool newCluster =
                            chunkEnd > chunkBegin &&
                            glyph.ClusterByte != word.Glyphs[chunkEnd - 1].ClusterByte;
                        if (chunkEnd > chunkBegin && newCluster &&
                            chunkWidth + advance > params.MaxWidth) {
                            break;
                        }
                        chunkWidth += advance;
                        ++chunkEnd;
                    }
                    if (chunkWidth > 0.0f) {
                        chunkWidth -= params.LetterSpacing;
                    }
                    std::vector<ShapedGlyph> chunkGlyphs(
                        word.Glyphs.begin() + static_cast<std::ptrdiff_t>(chunkBegin),
                        word.Glyphs.begin() + static_cast<std::ptrdiff_t>(chunkEnd));
                    std::vector<PendingGlyph> chunkPendings;
                    appendShapedGlyphs(chunkPendings, chunkGlyphs, baselineForLine());
                    const std::size_t chunkStartByte = word.Glyphs[chunkBegin].ClusterByte;
                    const std::size_t chunkEndByte =
                        chunkEnd < word.Glyphs.size() ? word.Glyphs[chunkEnd].ClusterByte
                                                      : word.End;
                    finishLine(chunkPendings, chunkWidth, chunkStartByte, chunkEndByte,
                               baselineForLine());
                    chunkBegin = chunkEnd;
                }
                currentWidth = 0.0f;
                continue;
            }
            if (!currentHasWord) {
                currentStartByte = word.Start;
                currentHasWord = true;
            }
            appendShapedGlyphs(currentPendings, word.Glyphs, baselineForLine());
            currentWidth += word.Width;
            currentEndByte = word.End;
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
