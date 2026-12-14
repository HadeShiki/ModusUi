#include "../Metal/MetalDevice.hpp"
#include "NullDevice.hpp"
#include "Rhi.hpp"
#include "../Vulkan/VulkanDevice.hpp"

#include <stdexcept>

namespace modusui::rendering::rhi {

std::unique_ptr<RhiDevice> RhiDevice::Create(Backend backend, void* nativeWindow) {
    switch (backend) {
        case Backend::Vulkan:
            return VulkanDevice::Create(nativeWindow);
        case Backend::Metal:
            return MetalDevice::Create(nativeWindow);
        case Backend::Null:
            return std::make_unique<NullDevice>();
    }
    throw std::runtime_error("ModusUi: unknown render backend");
}

} // namespace modusui::rendering::rhi
