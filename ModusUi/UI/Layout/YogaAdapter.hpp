#pragma once

#include "../Styling/Style.hpp"

struct YGNode;

namespace modusui::ui {

class Widget;

class YogaNode {
public:
    YogaNode();
    ~YogaNode();
    YogaNode(const YogaNode&) = delete;
    YogaNode& operator=(const YogaNode&) = delete;
    YogaNode(YogaNode&& other) noexcept;
    YogaNode& operator=(YogaNode&& other) noexcept;

    YGNode* Get() const { return Node; }
    void SetWidgetContext(Widget* widget);
    void SetMeasureEnabled(bool enabled);
    void Sync(const Style& style, bool visible);
    void MarkDirty();
    void Calculate(float width, float height);
    Rect Layout() const;
    void InsertChild(YogaNode* child, std::size_t index);
    void RemoveChild(YogaNode* child);
    void RemoveAllChildren();
    std::size_t ChildCount() const;
    YGNode* ChildAt(std::size_t index) const;

private:
    YGNode* Node = nullptr;
    bool MeasureEnabledFlag = false;
};

} // namespace modusui::ui
