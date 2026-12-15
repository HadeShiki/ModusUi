#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace modusui::text {

inline bool IsValidCodepoint(std::uint32_t codepoint) {
    return codepoint <= 0x10FFFF && !(codepoint >= 0xD800 && codepoint <= 0xDFFF);
}

inline bool DecodeNext(std::string_view text, std::size_t& index, std::uint32_t& codepoint) {
    if (index >= text.size()) {
        return false;
    }
    const auto first = static_cast<unsigned char>(text[index]);
    if (first < 0x80) {
        codepoint = first;
        index += 1;
        return true;
    }
    int length = 0;
    std::uint32_t value = 0;
    std::uint32_t minimum = 0;
    if (first >= 0xC2 && first <= 0xDF) {
        length = 2;
        value = first & 0x1F;
        minimum = 0x80;
    } else if (first >= 0xE0 && first <= 0xEF) {
        length = 3;
        value = first & 0x0F;
        minimum = 0x800;
    } else if (first >= 0xF0 && first <= 0xF4) {
        length = 4;
        value = first & 0x07;
        minimum = 0x10000;
    } else {
        codepoint = 0xFFFD;
        index += 1;
        return true;
    }
    if (index + static_cast<std::size_t>(length) > text.size()) {
        codepoint = 0xFFFD;
        index = text.size();
        return true;
    }
    for (int i = 1; i < length; ++i) {
        const auto byte = static_cast<unsigned char>(text[index + static_cast<std::size_t>(i)]);
        if ((byte & 0xC0) != 0x80) {
            codepoint = 0xFFFD;
            index += 1;
            return true;
        }
        value = (value << 6) | (byte & 0x3F);
    }
    index += static_cast<std::size_t>(length);
    if (value < minimum || !IsValidCodepoint(value)) {
        codepoint = 0xFFFD;
        return true;
    }
    codepoint = value;
    return true;
}

inline void Encode(std::uint32_t codepoint, std::string& out) {
    if (!IsValidCodepoint(codepoint)) {
        codepoint = 0xFFFD;
    }
    if (codepoint < 0x80) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

inline std::size_t PreviousBoundary(std::string_view text, std::size_t index) {
    if (index == 0) {
        return 0;
    }
    std::size_t cursor = index - 1;
    while (cursor > 0 && (static_cast<unsigned char>(text[cursor]) & 0xC0) == 0x80) {
        --cursor;
    }
    return cursor;
}

inline std::size_t NextBoundary(std::string_view text, std::size_t index) {
    if (index >= text.size()) {
        return text.size();
    }
    std::size_t cursor = index + 1;
    while (cursor < text.size() && (static_cast<unsigned char>(text[cursor]) & 0xC0) == 0x80) {
        ++cursor;
    }
    return cursor;
}

} // namespace modusui::text
