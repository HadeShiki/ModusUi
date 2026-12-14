#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace modusui::controls {

class Panel;

class Tabs : public Widget {
public:
    Tabs();
    const char* ClassName() const override { return "Tabs"; }

    void AddTab(std::string title, std::unique_ptr<Widget> content);
    void Select(int index);
    int ActiveIndex() const { return Active; }
    void OnTabChanged(std::function<void(int)> callback) { TabChangedCallback = std::move(callback); }

private:
    Widget* HeaderWidget = nullptr;
    Widget* ContentHost = nullptr;
    std::vector<Widget*> TabButtons;
    std::vector<Widget*> TabContents;
    int Active = -1;
    std::function<void(int)> TabChangedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::Tabs;
}
