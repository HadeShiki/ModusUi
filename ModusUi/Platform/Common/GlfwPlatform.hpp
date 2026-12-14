#pragma once

#include "IPlatformWindow.hpp"

#include <memory>

namespace modusui::platform {

class GlfwPlatform {
public:
    GlfwPlatform();
    ~GlfwPlatform();
    GlfwPlatform(const GlfwPlatform&) = delete;
    GlfwPlatform& operator=(const GlfwPlatform&) = delete;

    bool IsInitialized() const { return Initialized; }
    std::unique_ptr<IPlatformWindow> CreateWindow(const PlatformWindowDesc& desc);
    void PollOsEvents();
    void WaitEvents(double timeoutSeconds);

private:
    bool Initialized = false;
};

} // namespace modusui::platform
