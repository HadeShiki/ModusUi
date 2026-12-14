#pragma once

#include "../../Core/Object/BasicTypes.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace modusui::rendering::rhi {

enum class Backend { Vulkan, Metal, Null };

struct Vertex {
    float X = 0.0f;
    float Y = 0.0f;
    float U = 0.0f;
    float V = 0.0f;
    float R = 1.0f;
    float G = 1.0f;
    float B = 1.0f;
    float A = 1.0f;
};

class RhiTexture {
public:
    virtual ~RhiTexture() = default;
    virtual int Width() const = 0;
    virtual int Height() const = 0;
    virtual std::size_t GpuBytes() const = 0;
};

struct TextureDesc {
    int Width = 0;
    int Height = 0;
    const void* Pixels = nullptr;
    int Channels = 4;
};

class RhiSwapchain {
public:
    virtual ~RhiSwapchain() = default;
    virtual void Resize(int width, int height) = 0;
    virtual int Width() const = 0;
    virtual int Height() const = 0;
};

class RhiDevice {
public:
    virtual ~RhiDevice() = default;

    static std::unique_ptr<RhiDevice> Create(Backend backend, void* nativeWindow);

    virtual RhiSwapchain* CreateSwapchain(void* nativeWindow, int width, int height) = 0;
    virtual void DestroySwapchain(RhiSwapchain* swapchain) = 0;
    virtual RhiTexture* CreateTexture(const TextureDesc& desc) = 0;
    virtual void UpdateTextureRegion(RhiTexture* texture, int x, int y, int width, int height,
                                     const void* pixels, int channels) = 0;
    virtual void DestroyTexture(RhiTexture* texture) = 0;
    virtual bool BeginFrame(RhiSwapchain* swapchain) = 0;
    virtual void DrawBatch(std::span<const Vertex> vertices, std::span<const std::uint32_t> indices,
                           RhiTexture* texture, Rect scissorPhysical) = 0;
    virtual void EndFrame() = 0;
    virtual std::uint64_t FrameIndex() const = 0;
    virtual std::size_t GpuLiveBytes() const = 0;
    virtual std::size_t GpuPendingBytes() const = 0;
    virtual Backend GetBackend() const = 0;
    virtual void SetClearColor(Color color) { (void)color; }
};

} // namespace modusui::rendering::rhi
