#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <vector>

namespace modusui {

class FrameAllocator {
public:
    explicit FrameAllocator(std::size_t chunkBytes = 64 * 1024) : ChunkBytes(chunkBytes) {}
    FrameAllocator(const FrameAllocator&) = delete;
    FrameAllocator& operator=(const FrameAllocator&) = delete;

    void* Allocate(std::size_t bytes, std::size_t alignment = alignof(void*)) {
        bytes = AlignUp(bytes, alignment);
        if (bytes > ChunkBytes) {
            Blocks.push_back(std::make_unique<std::byte[]>(bytes));
            Offsets.push_back(bytes);
            return Blocks.back().get();
        }
        if (Blocks.empty() || Offsets.back() + bytes > ChunkBytes) {
            Blocks.push_back(std::make_unique<std::byte[]>(ChunkBytes));
            Offsets.push_back(0);
        }
        void* ptr = Blocks.back().get() + Offsets.back();
        Offsets.back() += bytes;
        BytesUsed += bytes;
        return ptr;
    }

    template <typename T, typename... Args>
    T* New(Args&&... args) {
        void* memory = Allocate(sizeof(T), alignof(T));
        return new (memory) T(std::forward<Args>(args)...);
    }

#if defined(_DEBUG)
    void Reset() {
        for (auto& block : Blocks) {
            std::memset(block.get(), 0xCD, ChunkBytes);
        }
        Offsets.assign(Blocks.size(), 0);
        BytesUsed = 0;
    }
#else
    void Reset() {
        Offsets.assign(Blocks.size(), 0);
        BytesUsed = 0;
    }
#endif

    std::size_t UsedBytes() const { return BytesUsed; }

private:
    static std::size_t AlignUp(std::size_t value, std::size_t alignment) {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    std::size_t ChunkBytes;
    std::vector<std::unique_ptr<std::byte[]>> Blocks;
    std::vector<std::size_t> Offsets;
    std::size_t BytesUsed = 0;
};

using ArenaAllocator = FrameAllocator;

} // namespace modusui
