#include "Application.hpp"

#include "../../Debug/Stats.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace modusui {

Application::Application() = default;

Application::~Application() {
    for (auto& entry : Windows) {
        CloseEntry(*entry);
    }
}

rendering::rhi::Backend Application::ParseBackend(const std::string& name) {
    if (name == "metal") {
        return rendering::rhi::Backend::Metal;
    }
    if (name == "null") {
        return rendering::rhi::Backend::Null;
    }
    return rendering::rhi::Backend::Vulkan;
}

rendering::rhi::Backend Application::DefaultBackend() {
#if defined(__APPLE__)
    return rendering::rhi::Backend::Metal;
#else
    return rendering::rhi::Backend::Vulkan;
#endif
}

Window& Application::CreateWindow(const std::string& title, int width, int height) {
    platform::PlatformWindowDesc desc;
    desc.Title = title;
    desc.Width = width;
    desc.Height = height;
    auto platformWindow = Platform.CreateWindow(desc);
    if (platformWindow == nullptr) {
        throw std::runtime_error("ModusUi: failed to create platform window (GLFW not initialized?)");
    }
    auto entry = std::make_unique<WindowEntry>();
    entry->WindowValue = std::make_unique<Window>(std::move(platformWindow), title);
    Window& window = *entry->WindowValue;
    Windows.push_back(std::move(entry));
    return window;
}

Application::WindowEntry* Application::FindEntry(Window& window) {
    for (auto& entry : Windows) {
        if (entry->WindowValue.get() == &window) {
            return entry.get();
        }
    }
    return nullptr;
}

void Application::CloseEntry(WindowEntry& entry) {
    if (entry.Device != nullptr && entry.Swapchain != nullptr) {
        entry.Device->DestroySwapchain(entry.Swapchain);
        entry.Swapchain = nullptr;
    }
    entry.Device.reset();
    entry.Context = nullptr;
    entry.WindowValue.reset();
}

void Application::Attach(Window& window, UiContext& context) {
    WindowEntry* entry = FindEntry(window);
    if (entry == nullptr) {
        throw std::runtime_error("ModusUi: Attach called with unknown window");
    }
    if (entry->Swapchain != nullptr) {
        entry->Device->DestroySwapchain(entry->Swapchain);
        entry->Swapchain = nullptr;
    }
    entry->Device.reset();
    entry->Context = &context;
    context.SetClipboard(&window);
    entry->Device = rendering::rhi::RhiDevice::Create(BackendValue, window.NativeHandle());
    const Size physical = window.PhysicalSize();
    entry->Swapchain = entry->Device->CreateSwapchain(
        window.NativeHandle(), std::max(1, static_cast<int>(physical.W)),
        std::max(1, static_cast<int>(physical.H)));
}

rendering::rhi::RhiDevice& Application::Device(Window& window) {
    WindowEntry* entry = FindEntry(window);
    if (entry == nullptr || entry->Device == nullptr) {
        throw std::runtime_error("ModusUi: window has no render device (call Attach first)");
    }
    return *entry->Device;
}

void Application::Run(int maxFrames) {
    using Clock = std::chrono::steady_clock;
    auto lastTime = Clock::now();
    int framesRendered = 0;
    bool firstFrame = true;

    while (!Windows.empty()) {
        const auto now = Clock::now();
        const double deltaSeconds =
            std::min(0.1, std::chrono::duration<double>(now - lastTime).count());
        lastTime = now;
        const double timeSeconds = std::chrono::duration<double>(now.time_since_epoch()).count();

        Platform.PollOsEvents();

        std::vector<WindowEntry*> closing;
        for (auto& entryPtr : Windows) {
            WindowEntry& entry = *entryPtr;
            if (entry.WindowValue == nullptr) {
                continue;
            }
            if (entry.WindowValue->ShouldClose()) {
                closing.push_back(&entry);
                continue;
            }
            const Size physical = entry.WindowValue->PhysicalSize();
            if (entry.Swapchain != nullptr &&
                (static_cast<int>(physical.W) != entry.Swapchain->Width() ||
                 static_cast<int>(physical.H) != entry.Swapchain->Height())) {
                entry.Swapchain->Resize(static_cast<int>(physical.W),
                                        static_cast<int>(physical.H));
            }
            std::vector<Event> events = entry.WindowValue->PollEvents();
            for (const Event& event : events) {
                entry.Input.Apply(event);
                if (entry.Context != nullptr) {
                    entry.Context->HandleEvent(event);
                }
            }
        }
        for (WindowEntry* entry : closing) {
            CloseEntry(*entry);
        }
        std::erase_if(Windows, [](const std::unique_ptr<WindowEntry>& entry) {
            return entry->WindowValue == nullptr;
        });
        if (Windows.empty()) {
            break;
        }

        bool needsFrame = firstFrame || (maxFrames > 0 && framesRendered < maxFrames);
        for (auto& entryPtr : Windows) {
            if (entryPtr->Context != nullptr &&
                (entryPtr->Context->NeedsPaint() || entryPtr->Context->NeedsLayout() ||
                 entryPtr->Context->IsAnimating())) {
                needsFrame = true;
            }
        }

        if (needsFrame) {
            debug::MutableStats().ResetFrame();
            for (auto& entryPtr : Windows) {
                WindowEntry& entry = *entryPtr;
                if (entry.Context == nullptr || entry.Device == nullptr) {
                    continue;
                }
                entry.Context->TickAnimations(deltaSeconds);
                entry.Context->Render(*entry.Device, entry.Swapchain, timeSeconds,
                                      entry.WindowValue->LogicalSize(),
                                      entry.WindowValue->ContentScale());
            }
            firstFrame = false;
            ++framesRendered;
            if (maxFrames > 0 && framesRendered >= maxFrames) {
                break;
            }
        } else {
            Platform.WaitEvents(0.05);
        }
    }
}

} // namespace modusui
