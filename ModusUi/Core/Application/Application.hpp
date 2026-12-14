#pragma once

#include "../../Input/Input.hpp"
#include "../../Platform/Common/GlfwPlatform.hpp"
#include "../../Platform/Common/IPlatformWindow.hpp"
#include "../../Rendering/RHI/Rhi.hpp"
#include "../../UI/Widget/UiContext.hpp"
#include "../../Window/Window.hpp"

#include <memory>
#include <string>
#include <vector>

namespace modusui {

class Application {
public:
    Application();
    ~Application();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    static rendering::rhi::Backend ParseBackend(const std::string& name);
    static rendering::rhi::Backend DefaultBackend();

    void SetBackend(rendering::rhi::Backend backend) { BackendValue = backend; }
    rendering::rhi::Backend Backend() const { return BackendValue; }
    bool PlatformReady() const { return Platform.IsInitialized(); }

    Window& CreateWindow(const std::string& title, int width = 1280, int height = 720);
    void Attach(Window& window, UiContext& context);
    rendering::rhi::RhiDevice& Device(Window& window);
    void Run(int maxFrames = -1);

    platform::NullFileDialog& FileDialog() { return FileDialogValue; }
    std::size_t WindowCount() const { return Windows.size(); }

private:
    struct WindowEntry {
        std::unique_ptr<Window> WindowValue;
        UiContext* Context = nullptr;
        std::unique_ptr<rendering::rhi::RhiDevice> Device;
        rendering::rhi::RhiSwapchain* Swapchain = nullptr;
        InputState Input;
    };

    WindowEntry* FindEntry(Window& window);
    void CloseEntry(WindowEntry& entry);

    platform::GlfwPlatform Platform;
    platform::NullFileDialog FileDialogValue;
    rendering::rhi::Backend BackendValue = DefaultBackend();
    std::vector<std::unique_ptr<WindowEntry>> Windows;
};

} // namespace modusui
