#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace modusui::rendering::text {

enum class BidiClass : std::uint8_t {
    L,
    R,
    AL,
    EN,
    ES,
    ET,
    AN,
    CS,
    NSM,
    B,
    S,
    WS,
    ON,
    BN,
    LRE,
    RLE,
    LRO,
    RLO,
    PDF,
    LRI,
    RLI,
    FSI,
    PDI,
};

struct BidiRange {
    std::uint32_t Start;
    std::uint32_t End;
    BidiClass Class;
};

struct MirrorPair {
    std::uint32_t Codepoint;
    std::uint32_t Mirror;
};

BidiClass GetBidiClass(char32_t codepoint);
bool GetMirroredCodepoint(char32_t codepoint, char32_t& out);

std::vector<int> ComputeEmbeddingLevels(std::span<const char32_t> text, int baseDirection = -1);

} // namespace modusui::rendering::text
