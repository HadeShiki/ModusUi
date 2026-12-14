#pragma once

#include "Rhi.hpp"

#include <unordered_map>

namespace modusui::rendering::rhi {

class NullTexture : public RhiTexture {
public:
    NullTexture(int width, int height) : WidthValue(width), HeightValue(height) {}
    int Width() const override { return WidthValue; }
    int Height() const override { return HeightValue; }
    std::size_t GpuBytes() const override {
        return static_cast<std::size_t>(WidthValue) * static_cast<std::size_t>(HeightValue) * 4;
    }

private:
    int WidthValue;
    int HeightValue;
};

class NullSwapchain : public RhiSwapchain {
public:
    NullSwapchain(int width, int height) : WidthValue(width), HeightValue(height) {}
    void Resize(int width, int height) override {
        WidthValue = width;
        HeightValue = height;
    }
    int Width() const override { return WidthValue; }
    int Height() const override { return HeightValue; }

private:
    int WidthValue;
    int HeightValue;
};

class NullDevice : public RhiDevice {
public:
    RhiSwapchain* CreateSwapchain(void* nativeWindow, int width, int height) override {
        (void)nativeWindow;
        auto* swapchain = new NullSwapchain(width, height);
        Swapchains[swapchain] = true;
        return swapchain;
    }
    void DestroySwapchain(RhiSwapchain* swapchain) override {
        Swapchains.erase(swapchain);
        delete swapchain;
    }
    RhiTexture* CreateTexture(const TextureDesc& desc) override {
        auto* texture = new NullTexture(desc.Width, desc.Height);
        Textures[texture] = true;
        LiveBytes += texture->GpuBytes();
        return texture;
    }
    void UpdateTextureRegion(RhiTexture* texture, int x, int y, int width, int height,
                             const void* pixels, int channels) override {
        (void)texture; (void)x; (void)y; (void)width; (void)height; (void)pixels; (void)channels;
        ++UpdateCalls;
    }
    void DestroyTexture(RhiTexture* texture) override {
        if (texture == nullptr) {
            return;
        }
        LiveBytes -= texture->GpuBytes();
        Textures.erase(texture);
        delete texture;
    }
    bool BeginFrame(RhiSwapchain* swapchain) override {
        (void)swapchain;
        return true;
    }
    void DrawBatch(std::span<const Vertex> vertices, std::span<const std::uint32_t> indices,
                   RhiTexture* texture, Rect scissorPhysical) override {
        (void)texture; (void)scissorPhysical;
        ++DrawCalls;
        TriangleCount += static_cast<long>(indices.size()) / 3;
        VertexTotal += vertices.size();
    }
    void EndFrame() override { ++FrameValue; }
    std::uint64_t FrameIndex() const override { return FrameValue; }
    std::size_t GpuLiveBytes() const override { return LiveBytes; }
    std::size_t GpuPendingBytes() const override { return 0; }
    Backend GetBackend() const override { return Backend::Null; }

    long DrawCalls = 0;
    long TriangleCount = 0;
    std::size_t VertexTotal = 0;
    long UpdateCalls = 0;

private:
    std::unordered_map<RhiSwapchain*, bool> Swapchains;
    std::unordered_map<RhiTexture*, bool> Textures;
    std::size_t LiveBytes = 0;
    std::uint64_t FrameValue = 0;
};

} // namespace modusui::rendering::rhi
