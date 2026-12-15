#include "GlfwPlatform.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <deque>

namespace modusui::platform {
namespace {

Key MapKey(int glfwKey) {
    switch (glfwKey) {
        case GLFW_KEY_A: return Key::A;
        case GLFW_KEY_B: return Key::B;
        case GLFW_KEY_C: return Key::C;
        case GLFW_KEY_D: return Key::D;
        case GLFW_KEY_E: return Key::E;
        case GLFW_KEY_F: return Key::F;
        case GLFW_KEY_G: return Key::G;
        case GLFW_KEY_H: return Key::H;
        case GLFW_KEY_I: return Key::I;
        case GLFW_KEY_J: return Key::J;
        case GLFW_KEY_K: return Key::K;
        case GLFW_KEY_L: return Key::L;
        case GLFW_KEY_M: return Key::M;
        case GLFW_KEY_N: return Key::N;
        case GLFW_KEY_O: return Key::O;
        case GLFW_KEY_P: return Key::P;
        case GLFW_KEY_Q: return Key::Q;
        case GLFW_KEY_R: return Key::R;
        case GLFW_KEY_S: return Key::S;
        case GLFW_KEY_T: return Key::T;
        case GLFW_KEY_U: return Key::U;
        case GLFW_KEY_V: return Key::V;
        case GLFW_KEY_W: return Key::W;
        case GLFW_KEY_X: return Key::X;
        case GLFW_KEY_Y: return Key::Y;
        case GLFW_KEY_Z: return Key::Z;
        case GLFW_KEY_0: return Key::Num0;
        case GLFW_KEY_1: return Key::Num1;
        case GLFW_KEY_2: return Key::Num2;
        case GLFW_KEY_3: return Key::Num3;
        case GLFW_KEY_4: return Key::Num4;
        case GLFW_KEY_5: return Key::Num5;
        case GLFW_KEY_6: return Key::Num6;
        case GLFW_KEY_7: return Key::Num7;
        case GLFW_KEY_8: return Key::Num8;
        case GLFW_KEY_9: return Key::Num9;
        case GLFW_KEY_SPACE: return Key::Space;
        case GLFW_KEY_ENTER: return Key::Enter;
        case GLFW_KEY_ESCAPE: return Key::Escape;
        case GLFW_KEY_TAB: return Key::Tab;
        case GLFW_KEY_BACKSPACE: return Key::Backspace;
        case GLFW_KEY_DELETE: return Key::Delete;
        case GLFW_KEY_LEFT: return Key::Left;
        case GLFW_KEY_RIGHT: return Key::Right;
        case GLFW_KEY_UP: return Key::Up;
        case GLFW_KEY_DOWN: return Key::Down;
        case GLFW_KEY_HOME: return Key::Home;
        case GLFW_KEY_END: return Key::End;
        case GLFW_KEY_PAGE_UP: return Key::PageUp;
        case GLFW_KEY_PAGE_DOWN: return Key::PageDown;
        case GLFW_KEY_LEFT_SHIFT:
        case GLFW_KEY_RIGHT_SHIFT: return Key::Shift;
        case GLFW_KEY_LEFT_CONTROL:
        case GLFW_KEY_RIGHT_CONTROL: return Key::Control;
        case GLFW_KEY_LEFT_ALT:
        case GLFW_KEY_RIGHT_ALT: return Key::Alt;
        case GLFW_KEY_LEFT_SUPER:
        case GLFW_KEY_RIGHT_SUPER: return Key::Super;
        case GLFW_KEY_F1: return Key::F1;
        case GLFW_KEY_F2: return Key::F2;
        case GLFW_KEY_F3: return Key::F3;
        case GLFW_KEY_F4: return Key::F4;
        case GLFW_KEY_F5: return Key::F5;
        case GLFW_KEY_F6: return Key::F6;
        case GLFW_KEY_F7: return Key::F7;
        case GLFW_KEY_F8: return Key::F8;
        case GLFW_KEY_F9: return Key::F9;
        case GLFW_KEY_F10: return Key::F10;
        case GLFW_KEY_F11: return Key::F11;
        case GLFW_KEY_F12: return Key::F12;
        default: return Key::Unknown;
    }
}

class GlfwWindow final : public IPlatformWindow {
public:
    explicit GlfwWindow(const PlatformWindowDesc& desc) {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, desc.Resizable ? GLFW_TRUE : GLFW_FALSE);
        Handle = glfwCreateWindow(desc.Width, desc.Height, desc.Title.c_str(), nullptr, nullptr);
        if (Handle == nullptr) {
            return;
        }
        glfwSetWindowUserPointer(Handle, this);
        if (GLFWmonitor* monitor = glfwGetPrimaryMonitor()) {
            if (const GLFWvidmode* mode = glfwGetVideoMode(monitor)) {
                float scaleX = 1.0f;
                float scaleY = 1.0f;
                glfwGetWindowContentScale(Handle, &scaleX, &scaleY);
                if (scaleX <= 0.0f) {
                    scaleX = 1.0f;
                }
                if (scaleY <= 0.0f) {
                    scaleY = 1.0f;
                }
                const int screenW = static_cast<int>(mode->width / scaleX * 0.95f);
                const int screenH = static_cast<int>(mode->height / scaleY * 0.95f);
                int currentW = 0;
                int currentH = 0;
                glfwGetWindowSize(Handle, &currentW, &currentH);
                const int clampedW = std::max(1, std::min(currentW, screenW));
                const int clampedH = std::max(1, std::min(currentH, screenH));
                if (clampedW != currentW || clampedH != currentH) {
                    glfwSetWindowSize(Handle, clampedW, clampedH);
                }
            }
        }
        glfwSetCursorPosCallback(Handle, [](GLFWwindow* window, double x, double y) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->Queue.push_back(MousePositionEvent{{static_cast<float>(x), static_cast<float>(y)}});
        });
        glfwSetMouseButtonCallback(Handle, [](GLFWwindow* window, int button, int action, int mods) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            self->Queue.push_back(MouseButtonEvent{
                {static_cast<float>(x), static_cast<float>(y)}, button, action == GLFW_PRESS, mods});
        });
        glfwSetScrollCallback(Handle, [](GLFWwindow* window, double dx, double dy) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            self->Queue.push_back(MouseWheelEvent{
                {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(dx),
                static_cast<float>(dy)});
        });
        glfwSetKeyCallback(Handle, [](GLFWwindow* window, int key, int, int action, int mods) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->Queue.push_back(KeyEvent{MapKey(key), action, mods});
        });
        glfwSetCharCallback(Handle, [](GLFWwindow* window, unsigned int codepoint) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->Queue.push_back(CharEvent{codepoint});
        });
        glfwSetFramebufferSizeCallback(Handle, [](GLFWwindow* window, int width, int height) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->Queue.push_back(self->MakeResizeEvent(width, height));
        });
        glfwSetWindowFocusCallback(Handle, [](GLFWwindow* window, int focused) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->Queue.push_back(FocusEvent{focused != 0});
        });
        glfwSetDropCallback(Handle, [](GLFWwindow* window, int count, const char** paths) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            DropFilesEvent drop;
            for (int i = 0; i < count; ++i) {
                drop.Paths.emplace_back(paths[i]);
            }
            self->Queue.push_back(std::move(drop));
        });
        Queue.push_back(MakeResizeEvent(0, 0));
    }

    ~GlfwWindow() override {
        if (Handle != nullptr) {
            glfwDestroyWindow(Handle);
        }
    }

    void* NativeHandle() override { return Handle; }

    Size LogicalSize() const override {
        int w = 0;
        int h = 0;
        if (Handle != nullptr) {
            glfwGetWindowSize(Handle, &w, &h);
        }
        return {static_cast<float>(w), static_cast<float>(h)};
    }

    Size PhysicalSize() const override {
        int w = 0;
        int h = 0;
        if (Handle != nullptr) {
            glfwGetFramebufferSize(Handle, &w, &h);
        }
        return {static_cast<float>(w), static_cast<float>(h)};
    }

    float ContentScale() const override {
        float x = 1.0f;
        float y = 1.0f;
        if (Handle != nullptr) {
            glfwGetWindowContentScale(Handle, &x, &y);
        }
        return x > 0.0f ? x : 1.0f;
    }

    void SetTitle(const std::string& title) override {
        if (Handle != nullptr) {
            glfwSetWindowTitle(Handle, title.c_str());
        }
    }

    bool ShouldClose() const override {
        return Handle == nullptr || glfwWindowShouldClose(Handle) != 0;
    }

    void RequestClose() override {
        if (Handle != nullptr) {
            glfwSetWindowShouldClose(Handle, GLFW_TRUE);
        }
    }

    std::vector<Event> DrainEvents() override {
        std::vector<Event> out;
        out.reserve(Queue.size());
        for (auto& event : Queue) {
            out.push_back(std::move(event));
        }
        Queue.clear();
        return out;
    }

    bool GetClipboardText(std::string& out) const override {
        const char* text = glfwGetClipboardString(nullptr);
        if (text == nullptr) {
            return false;
        }
        out = text;
        return true;
    }

    void SetClipboardText(const std::string& text) override {
        glfwSetClipboardString(nullptr, text.c_str());
    }

private:
    ResizeEvent MakeResizeEvent(int physicalWidth, int physicalHeight) const {
        Size physical = PhysicalSize();
        if (physicalWidth > 0 || physicalHeight > 0) {
            physical = {static_cast<float>(physicalWidth), static_cast<float>(physicalHeight)};
        }
        return {LogicalSize(), physical, ContentScale()};
    }

    GLFWwindow* Handle = nullptr;
    std::deque<Event> Queue;
};

} // namespace

GlfwPlatform::GlfwPlatform() {
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    Initialized = glfwInit() == GLFW_TRUE;
}

GlfwPlatform::~GlfwPlatform() {
    if (Initialized) {
        glfwTerminate();
    }
}

std::unique_ptr<IPlatformWindow> GlfwPlatform::CreateWindow(const PlatformWindowDesc& desc) {
    if (!Initialized) {
        return nullptr;
    }
    auto window = std::make_unique<GlfwWindow>(desc);
    if (window->NativeHandle() == nullptr) {
        return nullptr;
    }
    return window;
}

void GlfwPlatform::PollOsEvents() {
    if (Initialized) {
        glfwPollEvents();
    }
}

void GlfwPlatform::WaitEvents(double timeoutSeconds) {
    if (!Initialized) {
        return;
    }
    if (timeoutSeconds < 0.0) {
        glfwWaitEvents();
    } else {
        glfwWaitEventsTimeout(timeoutSeconds);
    }
}

} // namespace modusui::platform
