#include <ModusUi/Rendering/Text/Bidi.hpp>

#include <doctest/doctest.h>

#include <string>
#include <vector>

using namespace modusui::rendering::text;

namespace {

std::vector<int> LevelsOf(const std::u32string& text) {
    return ComputeEmbeddingLevels(std::span<const char32_t>(text.data(), text.size()));
}

} // namespace

TEST_CASE("Bidi class and mirroring lookups") {
    REQUIRE(GetBidiClass(U'a') == BidiClass::L);
    REQUIRE(GetBidiClass(0x05D0) == BidiClass::R);
    REQUIRE(GetBidiClass(0x0627) == BidiClass::AL);
    REQUIRE(GetBidiClass(0x0660) == BidiClass::AN);
    REQUIRE(GetBidiClass(0x20) == BidiClass::WS);
    REQUIRE(GetBidiClass(0x010349) == BidiClass::L);
    char32_t mirrored = 0;
    REQUIRE(GetMirroredCodepoint(U'(', mirrored));
    REQUIRE(mirrored == U')');
    REQUIRE_FALSE(GetMirroredCodepoint(U'a', mirrored));
}

TEST_CASE("Bidi embedding levels for plain directional text") {
    REQUIRE(LevelsOf(U"abc") == std::vector<int>{0, 0, 0});
    const std::u32string hebrewLatin = U"\u05D0\u05D1\u05D2 abc";
    REQUIRE(LevelsOf(hebrewLatin) == std::vector<int>{1, 1, 1, 1, 2, 2, 2});
    const std::u32string latinHebrewLatin = U"abc \u05D0\u05D1\u05D2 def";
    REQUIRE(LevelsOf(latinHebrewLatin) ==
            std::vector<int>{0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0});
    const std::u32string hebrewDigits = U"\u05D0\u05D1\u05D2 123";
    REQUIRE(LevelsOf(hebrewDigits) == std::vector<int>{1, 1, 1, 1, 2, 2, 2});
    const std::u32string arabicDigits = U"\u0627\u0660\u0661";
    REQUIRE(LevelsOf(arabicDigits) == std::vector<int>{1, 2, 2});
}

TEST_CASE("Bidi embedding levels with explicit embedding controls") {
    const std::u32string embedded = U"a\u202B\u05D0\u05D1\u202Cc";
    REQUIRE(LevelsOf(embedded) == std::vector<int>{0, 0, 1, 1, 1, 0});
    const std::u32string unmatchedPdf = U"a\u202Cb";
    REQUIRE(LevelsOf(unmatchedPdf) == std::vector<int>{0, 0, 0});
}

TEST_CASE("Bidi embedding levels with isolates") {
    const std::u32string isolate = U"a\u2067\u05D0\u05D1\u2069b";
    const auto levels = LevelsOf(isolate);
    REQUIRE(levels.size() == 6);
    REQUIRE(levels[0] == 0);
    REQUIRE(levels[2] == 1);
    REQUIRE(levels[3] == 1);
    REQUIRE(levels[5] == 0);
    const std::u32string fsiRtl = U"\u2068\u05D0\u2069x";
    const auto fsiLevels = LevelsOf(fsiRtl);
    REQUIRE(fsiLevels[1] == 1);
}

TEST_CASE("Bidi paragraph direction ignores strong characters inside isolates") {
    const std::u32string text = U"\u2067\u05D0\u2069abc";
    REQUIRE(LevelsOf(text) == std::vector<int>{0, 1, 0, 0, 0, 0});
}
