#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>

namespace modusui {

class GpuMemoryManager {
public:
    std::uint64_t Register(std::size_t bytes) {
        const std::uint64_t id = NextId++;
        LiveBytes += bytes;
        return id;
    }

    void Retire(std::uint64_t id, std::size_t bytes, std::uint64_t completedFrame,
                std::function<void()> destroy) {
        LiveBytes -= bytes;
        Retired.push_back({id, bytes, completedFrame, std::move(destroy)});
        PendingBytes += bytes;
    }

    void Tick(std::uint64_t currentFrame) {
        while (!Retired.empty() && Retired.front().ReadyFrame <= currentFrame) {
            Retired.front().Destroy();
            PendingBytes -= Retired.front().Bytes;
            Retired.pop_front();
        }
    }

    std::size_t LiveBytesValue() const { return LiveBytes; }
    std::size_t PendingBytesValue() const { return PendingBytes; }
    std::size_t PendingCount() const { return Retired.size(); }

private:
    struct RetiredEntry {
        std::uint64_t Id;
        std::size_t Bytes;
        std::uint64_t ReadyFrame;
        std::function<void()> Destroy;
    };

    std::uint64_t NextId = 1;
    std::size_t LiveBytes = 0;
    std::size_t PendingBytes = 0;
    std::deque<RetiredEntry> Retired;
};

} // namespace modusui
