#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace modusui::controls {

class Popup : public Widget {
public:
    Popup() { SetName("Popup"); }
    const char* ClassName() const override { return "Popup"; }

    Widget& SetContent(std::unique_ptr<Widget> content);
    Widget* Content() { return ContentWidget; }
    void OnPaint(Painter& painter) override;

private:
    Widget* ContentWidget = nullptr;
};

class Menu : public Widget {
public:
    Menu() { SetName("Menu"); }
    const char* ClassName() const override { return "Menu"; }

    void AddItem(std::string label, std::function<void()> callback);
    void Show(UiContext& context, Point at);
    void OnPaint(Painter& painter) override { Widget::OnPaint(painter); }
    AccessibleInfo Accessibility() const override;
};

} // namespace modusui::controls

namespace modusui {
using controls::Menu;
using controls::Popup;
}
