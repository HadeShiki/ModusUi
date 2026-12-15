#include "Bidi.hpp"

#include "BidiTables.hpp"

#include <algorithm>
#include <unordered_map>

namespace modusui::rendering::text {
namespace {

constexpr int MAX_EMBEDDING_LEVEL = 125;

bool IsIsolateInitiator(BidiClass type) {
    return type == BidiClass::LRI || type == BidiClass::RLI || type == BidiClass::FSI;
}

int LeastGreaterLevel(int level, bool odd) {
    int candidate = level + 1;
    if (odd && candidate % 2 == 0) {
        ++candidate;
    }
    if (!odd && candidate % 2 == 1) {
        ++candidate;
    }
    return candidate;
}

BidiClass DirType(int level) { return level % 2 != 0 ? BidiClass::R : BidiClass::L; }

struct ActiveEntry {
    std::size_t Index;
    BidiClass Type;
    int Level;
    int BaseLevel;
    int IsolateLevel;
};

} // namespace

BidiClass GetBidiClass(char32_t codepoint) {
    const auto cp = static_cast<std::uint32_t>(codepoint);
    const auto it = std::upper_bound(
        std::begin(kNonLClassRanges), std::end(kNonLClassRanges), cp,
        [](std::uint32_t value, const BidiRange& range) { return value < range.Start; });
    if (it == std::begin(kNonLClassRanges)) {
        return BidiClass::L;
    }
    const BidiRange& range = *(it - 1);
    return cp <= range.End ? range.Class : BidiClass::L;
}

bool GetMirroredCodepoint(char32_t codepoint, char32_t& out) {
    const auto cp = static_cast<std::uint32_t>(codepoint);
    const auto it = std::lower_bound(
        std::begin(kMirrorPairs), std::end(kMirrorPairs), cp,
        [](const MirrorPair& pair, std::uint32_t value) { return pair.Codepoint < value; });
    if (it == std::end(kMirrorPairs) || it->Codepoint != cp) {
        return false;
    }
    out = static_cast<char32_t>(it->Mirror);
    return true;
}

std::vector<int> ComputeEmbeddingLevels(std::span<const char32_t> text, int baseDirection) {
    const std::size_t count = text.size();
    std::vector<BidiClass> types(count);
    for (std::size_t i = 0; i < count; ++i) {
        types[i] = GetBidiClass(text[i]);
    }
    std::vector<int> levels(count, 0);

    int paragraphLevel = 0;
    if (baseDirection >= 0) {
        paragraphLevel = (baseDirection & 1) != 0 ? 1 : 0;
    } else {
        int isolateDepth = 0;
        for (BidiClass type : types) {
            if (type == BidiClass::PDI) {
                if (isolateDepth > 0) {
                    --isolateDepth;
                }
            } else if (IsIsolateInitiator(type)) {
                ++isolateDepth;
            } else if (type == BidiClass::B || type == BidiClass::S) {
                isolateDepth = 0;
            } else if (isolateDepth == 0 &&
                       (type == BidiClass::L || type == BidiClass::R ||
                        type == BidiClass::AL)) {
                paragraphLevel = type == BidiClass::L ? 0 : 1;
                break;
            }
        }
    }

    enum class OverrideStatus { Neutral, Ltr, Rtl };
    struct Frame {
        int Level;
        OverrideStatus Override;
        bool Isolate;
    };
    std::vector<Frame> stack;
    stack.push_back({paragraphLevel, OverrideStatus::Neutral, false});
    int overflowIsolateCount = 0;
    int overflowEmbeddingCount = 0;
    int validIsolateCount = 0;
    int isolateDepth = 0;

    std::vector<ActiveEntry> entries;
    entries.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        const BidiClass type = types[i];
        const int currentLevel = stack.back().Level;
        const OverrideStatus currentOverride = stack.back().Override;
        switch (type) {
            case BidiClass::B:
            case BidiClass::S:
                levels[i] = paragraphLevel;
                stack.resize(1);
                overflowIsolateCount = 0;
                overflowEmbeddingCount = 0;
                validIsolateCount = 0;
                isolateDepth = 0;
                break;
            case BidiClass::RLE:
            case BidiClass::LRE:
            case BidiClass::RLO:
            case BidiClass::LRO: {
                const bool odd = type == BidiClass::RLE || type == BidiClass::RLO;
                const int newLevel = LeastGreaterLevel(currentLevel, odd);
                levels[i] = currentLevel;
                if (newLevel <= MAX_EMBEDDING_LEVEL && overflowIsolateCount == 0 &&
                    overflowEmbeddingCount == 0) {
                    OverrideStatus override = OverrideStatus::Neutral;
                    if (type == BidiClass::LRO) {
                        override = OverrideStatus::Ltr;
                    } else if (type == BidiClass::RLO) {
                        override = OverrideStatus::Rtl;
                    }
                    stack.push_back({newLevel, override, false});
                } else if (overflowIsolateCount == 0) {
                    ++overflowEmbeddingCount;
                }
                break;
            }
            case BidiClass::PDF:
                levels[i] = currentLevel;
                if (overflowIsolateCount > 0) {
                    break;
                }
                if (overflowEmbeddingCount > 0) {
                    --overflowEmbeddingCount;
                } else if (!stack.back().Isolate && stack.size() > 1) {
                    stack.pop_back();
                }
                break;
            case BidiClass::BN:
                levels[i] = currentLevel;
                break;
            case BidiClass::LRI:
            case BidiClass::RLI:
            case BidiClass::FSI: {
                bool odd = false;
                if (type == BidiClass::RLI) {
                    odd = true;
                } else if (type == BidiClass::FSI) {
                    int depth = 0;
                    for (std::size_t j = i + 1; j < count; ++j) {
                        const BidiClass inner = types[j];
                        if (IsIsolateInitiator(inner)) {
                            ++depth;
                        } else if (inner == BidiClass::PDI) {
                            if (depth == 0) {
                                break;
                            }
                            --depth;
                        } else if (inner == BidiClass::B || inner == BidiClass::S) {
                            break;
                        } else if (depth == 0 && inner == BidiClass::L) {
                            break;
                        } else if (depth == 0 &&
                                   (inner == BidiClass::R || inner == BidiClass::AL)) {
                            odd = true;
                            break;
                        }
                    }
                }
                const int newLevel = LeastGreaterLevel(currentLevel, odd);
                levels[i] = currentLevel;
                BidiClass entryType = type;
                if (currentOverride == OverrideStatus::Ltr) {
                    entryType = BidiClass::L;
                } else if (currentOverride == OverrideStatus::Rtl) {
                    entryType = BidiClass::R;
                }
                entries.push_back({i, entryType, currentLevel, currentLevel, isolateDepth});
                if (newLevel <= MAX_EMBEDDING_LEVEL && overflowIsolateCount == 0 &&
                    overflowEmbeddingCount == 0) {
                    stack.push_back({newLevel, OverrideStatus::Neutral, true});
                    ++validIsolateCount;
                    ++isolateDepth;
                } else {
                    ++overflowIsolateCount;
                }
                break;
            }
            case BidiClass::PDI:
                if (overflowIsolateCount > 0) {
                    --overflowIsolateCount;
                    levels[i] = currentLevel;
                    entries.push_back({i, type, currentLevel, currentLevel, isolateDepth});
                } else if (validIsolateCount > 0) {
                    overflowEmbeddingCount = 0;
                    while (!stack.back().Isolate) {
                        stack.pop_back();
                    }
                    stack.pop_back();
                    --validIsolateCount;
                    if (isolateDepth > 0) {
                        --isolateDepth;
                    }
                    const int pushedLevel = stack.back().Level;
                    levels[i] = pushedLevel;
                    entries.push_back({i, type, pushedLevel, pushedLevel, isolateDepth});
                } else {
                    levels[i] = currentLevel;
                    entries.push_back({i, BidiClass::ON, currentLevel, currentLevel, isolateDepth});
                }
                break;
            default: {
                levels[i] = currentLevel;
                BidiClass entryType = type;
                if (currentOverride == OverrideStatus::Ltr) {
                    entryType = BidiClass::L;
                } else if (currentOverride == OverrideStatus::Rtl) {
                    entryType = BidiClass::R;
                }
                entries.push_back({i, entryType, currentLevel, currentLevel, isolateDepth});
                break;
            }
        }
    }

    std::vector<std::vector<std::size_t>> chains;
    {
        std::unordered_map<int, std::size_t> activeChainByIsolate;
        int maxIsolateSeen = 0;
        for (std::size_t entryIndex = 0; entryIndex < entries.size(); ++entryIndex) {
            const int iso = entries[entryIndex].IsolateLevel;
            if (iso < maxIsolateSeen) {
                for (int level = iso + 1; level <= maxIsolateSeen; ++level) {
                    activeChainByIsolate.erase(level);
                }
                maxIsolateSeen = iso;
            }
            maxIsolateSeen = std::max(maxIsolateSeen, iso);
            auto found = activeChainByIsolate.find(iso);
            std::size_t chainIndex = 0;
            if (found == activeChainByIsolate.end()) {
                chainIndex = chains.size();
                chains.emplace_back();
                activeChainByIsolate[iso] = chainIndex;
            } else {
                chainIndex = found->second;
            }
            chains[chainIndex].push_back(entryIndex);
        }
    }

    for (const auto& chain : chains) {
        std::size_t segmentBegin = 0;
        while (segmentBegin < chain.size()) {
            const int segmentLevel = entries[chain[segmentBegin]].BaseLevel;
            std::size_t segmentEnd = segmentBegin + 1;
            while (segmentEnd < chain.size() &&
                   entries[chain[segmentEnd]].BaseLevel == segmentLevel) {
                ++segmentEnd;
            }
            const BidiClass sorType =
                segmentBegin > 0
                    ? DirType(std::max(entries[chain[segmentBegin - 1]].BaseLevel, segmentLevel))
                    : DirType(std::max(paragraphLevel, segmentLevel));
            const BidiClass eorType =
                segmentEnd < chain.size()
                    ? DirType(std::max(entries[chain[segmentEnd]].BaseLevel, segmentLevel))
                    : DirType(std::max(paragraphLevel, segmentLevel));
            const std::size_t segmentSize = segmentEnd - segmentBegin;
            auto entryAt = [&](std::size_t segmentPos) -> ActiveEntry& {
                return entries[chain[segmentBegin + segmentPos]];
            };

            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type == BidiClass::NSM) {
                    entry.Type = pos > 0 ? entryAt(pos - 1).Type : sorType;
                }
            }
            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type != BidiClass::EN) {
                    continue;
                }
                BidiClass found = sorType;
                for (std::size_t back = pos; back > 0;) {
                    --back;
                    const BidiClass prevType = entryAt(back).Type;
                    if (prevType == BidiClass::L || prevType == BidiClass::R ||
                        prevType == BidiClass::AL) {
                        found = prevType;
                        break;
                    }
                }
                if (found == BidiClass::AL) {
                    entry.Type = BidiClass::AN;
                }
            }
            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type == BidiClass::AL) {
                    entry.Type = BidiClass::R;
                }
            }
            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type != BidiClass::ES && entry.Type != BidiClass::CS) {
                    continue;
                }
                const BidiClass prevType = pos > 0 ? entryAt(pos - 1).Type : sorType;
                const BidiClass nextType =
                    pos + 1 < segmentSize ? entryAt(pos + 1).Type : eorType;
                if (entry.Type == BidiClass::ES && prevType == BidiClass::EN &&
                    nextType == BidiClass::EN) {
                    entry.Type = BidiClass::EN;
                } else if (entry.Type == BidiClass::CS && prevType == BidiClass::EN &&
                           nextType == BidiClass::EN) {
                    entry.Type = BidiClass::EN;
                } else if (entry.Type == BidiClass::CS && prevType == BidiClass::AN &&
                           nextType == BidiClass::AN) {
                    entry.Type = BidiClass::AN;
                }
            }
            for (std::size_t pos = 0; pos < segmentSize;) {
                if (entryAt(pos).Type != BidiClass::ET) {
                    ++pos;
                    continue;
                }
                std::size_t runEnd = pos;
                while (runEnd < segmentSize && entryAt(runEnd).Type == BidiClass::ET) {
                    ++runEnd;
                }
                const BidiClass prevType = pos > 0 ? entryAt(pos - 1).Type : sorType;
                const BidiClass nextType =
                    runEnd < segmentSize ? entryAt(runEnd).Type : eorType;
                if (prevType == BidiClass::EN || nextType == BidiClass::EN) {
                    for (std::size_t k = pos; k < runEnd; ++k) {
                        entryAt(k).Type = BidiClass::EN;
                    }
                }
                pos = runEnd;
            }
            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type == BidiClass::ES || entry.Type == BidiClass::ET ||
                    entry.Type == BidiClass::CS) {
                    entry.Type = BidiClass::ON;
                }
            }
            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                if (entry.Type != BidiClass::EN) {
                    continue;
                }
                BidiClass found = sorType;
                for (std::size_t back = pos; back > 0;) {
                    --back;
                    const BidiClass prevType = entryAt(back).Type;
                    if (prevType == BidiClass::L || prevType == BidiClass::R) {
                        found = prevType;
                        break;
                    }
                }
                if (found == BidiClass::L) {
                    entry.Type = BidiClass::L;
                }
            }

            auto isNeutral = [](BidiClass type) {
                return type == BidiClass::WS || type == BidiClass::ON ||
                       type == BidiClass::LRI || type == BidiClass::RLI ||
                       type == BidiClass::FSI || type == BidiClass::PDI;
            };
            auto strongGroup = [](BidiClass type) -> BidiClass {
                if (type == BidiClass::L) {
                    return BidiClass::L;
                }
                if (type == BidiClass::R || type == BidiClass::EN ||
                    type == BidiClass::AN) {
                    return BidiClass::R;
                }
                return BidiClass::ON;
            };
            for (std::size_t pos = 0; pos < segmentSize;) {
                if (!isNeutral(entryAt(pos).Type)) {
                    ++pos;
                    continue;
                }
                std::size_t runEnd = pos;
                while (runEnd < segmentSize && isNeutral(entryAt(runEnd).Type)) {
                    ++runEnd;
                }
                const BidiClass beforeGroup =
                    pos > 0 ? strongGroup(entryAt(pos - 1).Type) : strongGroup(sorType);
                const BidiClass afterGroup =
                    runEnd < segmentSize ? strongGroup(entryAt(runEnd).Type)
                                         : strongGroup(eorType);
                BidiClass resolved = DirType(segmentLevel);
                if (beforeGroup == afterGroup && beforeGroup != BidiClass::ON) {
                    resolved = beforeGroup;
                }
                for (std::size_t k = pos; k < runEnd; ++k) {
                    entryAt(k).Type = resolved;
                }
                pos = runEnd;
            }

            for (std::size_t pos = 0; pos < segmentSize; ++pos) {
                ActiveEntry& entry = entryAt(pos);
                int level = entry.Level;
                if (level % 2 == 0) {
                    if (entry.Type == BidiClass::R) {
                        level += 1;
                    } else if (entry.Type == BidiClass::AN || entry.Type == BidiClass::EN) {
                        level += 2;
                    }
                } else {
                    if (entry.Type == BidiClass::L || entry.Type == BidiClass::EN ||
                        entry.Type == BidiClass::AN) {
                        level += 1;
                    }
                }
                entry.Level = level;
                levels[entry.Index] = level;
            }

            segmentBegin = segmentEnd;
        }
    }

    for (std::size_t back = entries.size(); back > 0;) {
        --back;
        if (entries[back].Type != BidiClass::WS) {
            break;
        }
        levels[entries[back].Index] = paragraphLevel;
    }

    return levels;
}

} // namespace modusui::rendering::text
