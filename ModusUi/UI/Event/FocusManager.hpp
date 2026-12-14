#pragma once

#include "../Widget/Widget.hpp"

#include <vector>

namespace modusui::ui {

class FocusManager {
public:
    Widget* Focused() const { return FocusedWidget; }
    void SetFocused(Widget* widget);
    void FocusNext(Widget* root);
    void FocusPrevious(Widget* root);
    void OnWidgetRemoved(Widget* widget);

    static std::vector<Widget*> CollectFocusable(Widget* root);

private:
    Widget* FocusedWidget = nullptr;
};

} // namespace modusui::ui
