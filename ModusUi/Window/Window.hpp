#pragma once

#include "../Core/Event/Event.hpp"
#include "../Core/Object/BasicTypes.hpp"
#include "../Platform/Common/IPlatformWindow.hpp"

#include <memory>
#include <string>
#include <vector>

namespace modusui {

class Window : public platform::IClipboard {
public:
    Window(std::unique_ptr<platform::IPlatformWindow> platformWindow, std::string title);
    ~Window() = default;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void* NativeHandle() { return Platform->NativeHandle(); }
    platform::IPlatformWindow& PlatformWindow() { return *Platform; }

    Size LogicalSize() const;
    Size PhysicalSize() const;
    float ContentScale() const;
    float RenderScale() const;
    void SetTitle(const std::string& title);
    bool ShouldClose() const;
    void RequestClose();

    std::vector<Event> PollEvents();

    bool GetClipboardText(std::string& out) const;
    void SetClipboardText(const std::string& text);
    bool GetText(std::string& out) const override { return GetClipboardText(out); }
    void SetText(const std::string& text) override { SetClipboardText(text); }

private:
    std::unique_ptr<platform::IPlatformWindow> Platform;
    Size CachedLogical{1280.0f, 720.0f};
    Size CachedPhysical{1280.0f, 720.0f};
    float CachedScale = 1.0f;
};

} // namespace modusui
