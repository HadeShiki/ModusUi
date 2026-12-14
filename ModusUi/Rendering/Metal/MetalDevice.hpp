#pragma once

#include "../RHI/Rhi.hpp"

namespace modusui::rendering {

class MetalDevice final : public rhi::RhiDevice {
public:
    static std::unique_ptr<MetalDevice> Create(void* nativeWindow);

    rhi::RhiSwapchain* CreateSwapchain(void* nativeWindow, int width, int height) override;
    void DestroySwapchain(rhi::RhiSwapchain* swapchain) override;
    rhi::RhiTexture* CreateTexture(const rhi::TextureDesc& desc) override;
    void UpdateTextureRegion(rhi::RhiTexture* texture, int x, int y, int width, int height,
                             const void* pixels, int channels) override;
    void DestroyTexture(rhi::RhiTexture* texture) override;
    bool BeginFrame(rhi::RhiSwapchain* swapchain) override;
    void DrawBatch(std::span<const rhi::Vertex> vertices,
                   std::span<const std::uint32_t> indices, rhi::RhiTexture* texture,
                   Rect scissorPhysical) override;
    void EndFrame() override;
    std::uint64_t FrameIndex() const override;
    std::size_t GpuLiveBytes() const override;
    std::size_t GpuPendingBytes() const override;
    rhi::Backend GetBackend() const override;
};

} // namespace modusui::rendering
