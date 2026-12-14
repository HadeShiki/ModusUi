#include "MetalDevice.hpp"

#include <stdexcept>

namespace modusui::rendering {

std::unique_ptr<MetalDevice> MetalDevice::Create(void* nativeWindow) {
    (void)nativeWindow;
    throw std::runtime_error(
        "ModusUi: Metal backend is not implemented yet (macOS, Phase 7). "
        "Build with MODUSUI_BACKEND=vulkan on Windows/Linux for now.");
}

rhi::RhiSwapchain* MetalDevice::CreateSwapchain(void*, int, int) { return nullptr; }
void MetalDevice::DestroySwapchain(rhi::RhiSwapchain*) {}
rhi::RhiTexture* MetalDevice::CreateTexture(const rhi::TextureDesc&) { return nullptr; }
void MetalDevice::UpdateTextureRegion(rhi::RhiTexture*, int, int, int, int, const void*, int) {}
void MetalDevice::DestroyTexture(rhi::RhiTexture*) {}
bool MetalDevice::BeginFrame(rhi::RhiSwapchain*) { return false; }
void MetalDevice::DrawBatch(std::span<const rhi::Vertex>, std::span<const std::uint32_t>,
                            rhi::RhiTexture*, Rect) {}
void MetalDevice::EndFrame() {}
std::uint64_t MetalDevice::FrameIndex() const { return 0; }
std::size_t MetalDevice::GpuLiveBytes() const { return 0; }
std::size_t MetalDevice::GpuPendingBytes() const { return 0; }
rhi::Backend MetalDevice::GetBackend() const { return rhi::Backend::Metal; }

} // namespace modusui::rendering
