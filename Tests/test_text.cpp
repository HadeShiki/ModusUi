#include <ModusUi/Rendering/Text/TextSystem.hpp>
#include <ModusUi/Rendering/Text/Utf8.hpp>

#include <doctest/doctest.h>

#include <string>
#include <vector>

using namespace modusui;
using namespace modusui::rendering::text;
using namespace modusui::text;

TEST_CASE("UTF-8 decode/encode round trip") {
    const std::string text = "a\xC3\xA9\xE2\x82\xAC" "b";
    std::size_t index = 0;
    std::uint32_t cp = 0;
    REQUIRE(DecodeNext(text, index, cp));
    REQUIRE(cp == 'a');
    REQUIRE(DecodeNext(text, index, cp));
    REQUIRE(cp == 0xE9);
    REQUIRE(DecodeNext(text, index, cp));
    REQUIRE(cp == 0x20AC);
    REQUIRE(DecodeNext(text, index, cp));
    REQUIRE(cp == 'b');
    REQUIRE_FALSE(DecodeNext(text, index, cp));

    std::string encoded;
    text::Encode(0x20AC, encoded);
    REQUIRE(encoded == "\xE2\x82\xAC");
    REQUIRE(text::PreviousBoundary(text, 6) == 3);
    REQUIRE(text::NextBoundary(text, 1) == 3);
}

TEST_CASE("UTF-8 decoder rejects overlong, surrogate and out-of-range sequences") {
    auto decodeAll = [](const std::string& input) {
        std::vector<std::uint32_t> out;
        std::size_t index = 0;
        std::uint32_t cp = 0;
        while (DecodeNext(input, index, cp)) {
            out.push_back(cp);
        }
        return out;
    };
    REQUIRE(decodeAll("\xC0\xAF") == std::vector<std::uint32_t>{0xFFFD, 0xFFFD});
    REQUIRE(decodeAll("\xC1\xBF") == std::vector<std::uint32_t>{0xFFFD, 0xFFFD});
    REQUIRE(decodeAll("\xE0\x80\xAF") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xED\xA0\x80") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xED\xBF\xBF") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xF4\x90\x80\x80") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xF5\x80\x80\x80") == std::vector<std::uint32_t>{0xFFFD, 0xFFFD, 0xFFFD, 0xFFFD});
    REQUIRE(decodeAll("\x80") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xFF") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xE2\x82") == std::vector<std::uint32_t>{0xFFFD});
    REQUIRE(decodeAll("\xF0\x9F\x98\x80") == std::vector<std::uint32_t>{0x1F600});
    REQUIRE(decodeAll("\xF4\x8F\xBF\xBF") == std::vector<std::uint32_t>{0x10FFFF});
}

TEST_CASE("UTF-8 encoder clamps invalid codepoints to U+FFFD") {
    std::string out;
    text::Encode(0xD800, out);
    REQUIRE(out == "\xEF\xBF\xBD");
    out.clear();
    text::Encode(0x110000, out);
    REQUIRE(out == "\xEF\xBF\xBD");
    out.clear();
    text::Encode(0x10FFFF, out);
    REQUIRE(out == "\xF4\x8F\xBF\xBF");
    REQUIRE_FALSE(text::IsValidCodepoint(0xDFFF));
    REQUIRE(text::IsValidCodepoint(0x10FFFF));
}

TEST_CASE("TextSystem measures with the platform default font") {
    TextSystem text;
    if (!text.IsInitialized()) {
        WARN("FreeType failed to initialize; skipping font test");
        return;
    }
    FontId font = text.LoadDefaultFont();
    if (!font.Valid()) {
        WARN("No default font found on this system; skipping measurement test");
        return;
    }
    const Size measure = text.Measure("Hello", font, 20.0f);
    REQUIRE(measure.W > 0.0f);
    REQUIRE(measure.H > 0.0f);

    LayoutParams params;
    params.Font = font;
    params.Size = 20.0f;
    params.MaxWidth = 60.0f;
    params.Wrap = true;
    auto wrapped = text.Layout("one two three four five six", params);
    REQUIRE(wrapped->Lines.size() >= 2);
    REQUIRE(wrapped->Height > 20.0f);

    auto again = text.Layout("one two three four five six", params);
    REQUIRE(again.get() == wrapped.get());
    REQUIRE(text.CacheSize() >= 1);
}
