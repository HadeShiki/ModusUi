#pragma once

// Reserved for a future DirectX12 backend (Windows). Intentionally a stub:
// implementing D3D12 before Vulkan/Metal ship only doubles the surface area.

namespace modusui::rendering::directx12 {

struct BackendInfo {
    static constexpr const char* Status = "stub - not implemented";
};

} // namespace modusui::rendering::directx12
