#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <unordered_map>

namespace modusui {

class ResourceAllocator {
public:
    template <typename T, typename Creator>
    T* Acquire(std::uint64_t key, std::size_t bytes, Creator&& creator) {
        auto it = Entries.find(key);
        if (it != Entries.end()) {
            it->second.RefCount += 1;
            return static_cast<T*>(it->second.Ptr);
        }
        void* ptr = creator();
        if (ptr == nullptr) {
            return nullptr;
        }
        Entry entry;
        entry.Ptr = ptr;
        entry.Bytes = bytes;
        entry.RefCount = 1;
        entry.Destroy = [ptr](void*) { delete static_cast<T*>(ptr); };
        Entries.emplace(key, std::move(entry));
        LiveBytes += bytes;
        return static_cast<T*>(ptr);
    }

    void Release(std::uint64_t key) {
        auto it = Entries.find(key);
        if (it == Entries.end()) {
            return;
        }
        it->second.RefCount -= 1;
        if (it->second.RefCount <= 0) {
            LiveBytes -= it->second.Bytes;
            it->second.Destroy(it->second.Ptr);
            Entries.erase(it);
        }
    }

    bool Contains(std::uint64_t key) const { return Entries.contains(key); }
    std::size_t Count() const { return Entries.size(); }
    std::size_t Bytes() const { return LiveBytes; }

    void ReleaseAll() {
        for (auto& [key, entry] : Entries) {
            entry.Destroy(entry.Ptr);
        }
        Entries.clear();
        LiveBytes = 0;
    }

private:
    struct Entry {
        void* Ptr = nullptr;
        std::size_t Bytes = 0;
        int RefCount = 0;
        std::function<void(void*)> Destroy;
    };

    std::unordered_map<std::uint64_t, Entry> Entries;
    std::size_t LiveBytes = 0;
};

} // namespace modusui
