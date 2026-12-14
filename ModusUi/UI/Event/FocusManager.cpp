#include "FocusManager.hpp"

namespace modusui::ui {

void FocusManager::SetFocused(Widget* widget) {
    if (FocusedWidget == widget) {
        return;
    }
    if (FocusedWidget != nullptr) {
        FocusedWidget->SetFocusFlag(false);
        FocusedWidget->OnFocusChanged(false);
        FocusedWidget->MarkDirty(DirtyPaint);
    }
    FocusedWidget = widget;
    if (FocusedWidget != nullptr) {
        FocusedWidget->SetFocusFlag(true);
        FocusedWidget->OnFocusChanged(true);
        FocusedWidget->MarkDirty(DirtyPaint);
    }
}

std::vector<Widget*> FocusManager::CollectFocusable(Widget* root) {
    std::vector<Widget*> result;
    if (root == nullptr) {
        return result;
    }
    std::function<void(Widget*)> visit = [&](Widget* widget) {
        if (!widget->IsVisible()) {
            return;
        }
        if (widget->IsFocusable()) {
            result.push_back(widget);
        }
        for (Widget* child : widget->ChildWidgets()) {
            visit(child);
        }
    };
    visit(root);
    return result;
}

void FocusManager::FocusNext(Widget* root) {
    std::vector<Widget*> focusable = CollectFocusable(root);
    if (focusable.empty()) {
        SetFocused(nullptr);
        return;
    }
    for (std::size_t i = 0; i < focusable.size(); ++i) {
        if (focusable[i] == FocusedWidget) {
            SetFocused(focusable[(i + 1) % focusable.size()]);
            return;
        }
    }
    SetFocused(focusable.front());
}

void FocusManager::FocusPrevious(Widget* root) {
    std::vector<Widget*> focusable = CollectFocusable(root);
    if (focusable.empty()) {
        SetFocused(nullptr);
        return;
    }
    for (std::size_t i = focusable.size(); i-- > 0;) {
        if (focusable[i] == FocusedWidget) {
            SetFocused(focusable[(i + focusable.size() - 1) % focusable.size()]);
            return;
        }
    }
    SetFocused(focusable.back());
}

void FocusManager::OnWidgetRemoved(Widget* widget) {
    if (FocusedWidget == widget) {
        FocusedWidget->SetFocusFlag(false);
        FocusedWidget = nullptr;
    }
}

} // namespace modusui::ui
