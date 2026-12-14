#pragma once

#include "FrameAllocator.hpp"

namespace modusui {

class PoolAllocator {
public:
    PoolAllocator(std::size_t objectBytes, std::size_t objectsPerBlock = 64)
        : ObjectBytes(AlignUp(objectBytes, alignof(void*))), PerBlock(objectsPerBlock) {}
    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;
    ~PoolAllocator() = default;

    void* Allocate() {
        if (FreeList.empty()) {
            Grow();
        }
        void* ptr = FreeList.back();
        FreeList.pop_back();
        ++LiveCount;
        return ptr;
    }

    void Free(void* ptr) {
        if (ptr == nullptr) {
            return;
        }
        FreeList.push_back(ptr);
        --LiveCount;
    }

    std::size_t Live() const { return LiveCount; }

private:
    static std::size_t AlignUp(std::size_t value, std::size_t alignment) {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    void Grow() {
        Blocks.push_back(std::make_unique<std::byte[]>(ObjectBytes * PerBlock));
        std::byte* base = Blocks.back().get();
        for (std::size_t i = 0; i < PerBlock; ++i) {
            FreeList.push_back(base + i * ObjectBytes);
        }
    }

    std::size_t ObjectBytes;
    std::size_t PerBlock;
    std::vector<std::unique_ptr<std::byte[]>> Blocks;
    std::vector<void*> FreeList;
    std::size_t LiveCount = 0;
};

template <typename T>
class Pool {
public:
    explicit Pool(std::size_t objectsPerBlock = 64) : Allocator(sizeof(T), objectsPerBlock) {}

    template <typename... Args>
    T* New(Args&&... args) {
        void* memory = Allocator.Allocate();
        return new (memory) T(std::forward<Args>(args)...);
    }

    void Delete(T* ptr) {
        if (ptr == nullptr) {
            return;
        }
        ptr->~T();
        Allocator.Free(ptr);
    }

    std::size_t Live() const { return Allocator.Live(); }

private:
    PoolAllocator Allocator;
};

} // namespace modusui
