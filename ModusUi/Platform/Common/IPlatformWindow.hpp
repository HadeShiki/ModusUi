#pragma once

#include "../../Core/Event/Event.hpp"
#include "../../Core/Object/BasicTypes.hpp"

#include <string>
#include <vector>

namespace modusui::platform {

struct PlatformWindowDesc {
    std::string Title = "ModusUi";
    int Width = 1280;
    int Height = 720;
    bool Resizable = true;
};

class IPlatformWindow {
public:
    virtual ~IPlatformWindow() = default;

    virtual void* NativeHandle() = 0;
    virtual Size LogicalSize() const = 0;
    virtual Size PhysicalSize() const = 0;
    virtual float ContentScale() const = 0;
    virtual void SetTitle(const std::string& title) = 0;
    virtual bool ShouldClose() const = 0;
    virtual void RequestClose() = 0;
    virtual std::vector<Event> DrainEvents() = 0;
    virtual bool GetClipboardText(std::string& out) const = 0;
    virtual void SetClipboardText(const std::string& text) = 0;
};

class IClipboard {
public:
    virtual ~IClipboard() = default;
    virtual bool GetText(std::string& out) const = 0;
    virtual void SetText(const std::string& text) = 0;
};

class IFileDialog {
public:
    virtual ~IFileDialog() = default;
    virtual bool OpenFile(const std::string& title, std::string& outPath) = 0;
    virtual bool SaveFile(const std::string& title, std::string& outPath) = 0;
};

class NullFileDialog final : public IFileDialog {
public:
    bool OpenFile(const std::string&, std::string&) override { return false; }
    bool SaveFile(const std::string&, std::string&) override { return false; }
};

bool IsDarkModePreferred();

} // namespace modusui::platform
