#include <ModusUi/Rendering/Text/TextSystem.hpp>
#include <ModusUi/Rendering/Text/Utf8.hpp>

#include <doctest/doctest.h>

#include <string>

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
