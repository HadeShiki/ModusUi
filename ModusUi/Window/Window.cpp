#include "Window.hpp"

#include <algorithm>
#include <utility>

namespace modusui {

Window::Window(std::unique_ptr<platform::IPlatformWindow> platformWindow, std::string title)
    : Platform(std::move(platformWindow)) {
    CachedLogical = LogicalSize();
    CachedPhysical = PhysicalSize();
    CachedScale = ContentScale();
    (void)title;
}

Size Window::LogicalSize() const {
    Size size = Platform->LogicalSize();
    return size.W > 0.0f ? size : CachedLogical;
}

Size Window::PhysicalSize() const {
    Size size = Platform->PhysicalSize();
    return size.W > 0.0f ? size : CachedPhysical;
}

float Window::ContentScale() const {
    const float scale = Platform->ContentScale();
    return scale > 0.0f ? scale : CachedScale;
}

float Window::RenderScale() const {
    const Size logical = LogicalSize();
    const Size physical = PhysicalSize();
    if (logical.W > 0.0f && physical.W > 0.0f) {
        return physical.W / logical.W;
    }
    return ContentScale();
}

void Window::SetTitle(const std::string& title) { Platform->SetTitle(title); }

bool Window::GetClipboardText(std::string& out) const { return Platform->GetClipboardText(out); }
void Window::SetClipboardText(const std::string& text) { Platform->SetClipboardText(text); }
bool Window::ShouldClose() const { return Platform->ShouldClose(); }
void Window::RequestClose() { Platform->RequestClose(); }

std::vector<Event> Window::PollEvents() {
    std::vector<Event> events = Platform->DrainEvents();
    for (const Event& event : events) {
        if (const auto* resize = std::get_if<ResizeEvent>(&event)) {
            if (resize->Logical.W > 0.0f) {
                CachedLogical = resize->Logical;
            }
            if (resize->Physical.W > 0.0f) {
                CachedPhysical = resize->Physical;
            }
            if (resize->Scale > 0.0f) {
                CachedScale = resize->Scale;
            }
        }
    }
    CachedLogical = LogicalSize();
    CachedPhysical = PhysicalSize();
    CachedScale = ContentScale();
    return events;
}

} // namespace modusui
