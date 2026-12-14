#pragma once

#include "../../Core/Event/Event.hpp"
#include "../../Core/Object/Object.hpp"
#include "../Accessibility/Accessible.hpp"
#include "../Layout/YogaAdapter.hpp"
#include "../Styling/Style.hpp"
#include "../../Rendering/Text/TextSystem.hpp"
#include "../../Themes/Theme.hpp"
#include "Painter.hpp"

#include <functional>
#include <memory>
#include <utility>

namespace modusui {

class UiContext;

namespace ui {

class Widget : public Object {
public:
    using PaintCallback = std::function<void(Painter&, Widget&)>;

    Widget();
    ~Widget() override = default;
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    const char* ClassName() const override { return "Widget"; }

    template <typename T, typename... Args>
    T& Add(Args&&... args) {
        auto child = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *child;
        AddChildWidget(std::move(child));
        return ref;
    }

    Widget& AddChildWidget(std::unique_ptr<Widget> child);
    Widget& InsertChildWidgetAt(std::unique_ptr<Widget> child, std::size_t index);
    bool RemoveChildWidget(Widget* child);

    const Style& GetStyle() const { return StyleValue; }
    Style& MutableStyle() {
        MarkDirty(DirtyStyle | DirtyLayout | DirtyPaint);
        return StyleValue;
    }
    void SetStyle(Style style) {
        StyleValue = std::move(style);
        MarkDirty(DirtyStyle | DirtyLayout | DirtyPaint);
    }

    const Rect& Bounds() const { return BoundsValue; }
    void SetLayoutBounds(Rect bounds);
    Rect ContentBounds() const;

    YogaNode& Yoga() { return YogaValue; }
    void SyncToYoga();

    bool IsFocusable() const { return FocusableFlag && IsVisible() && IsEnabled(); }
    void SetFocusable(bool focusable) {
        FocusableFlag = focusable;
        MarkDirty(DirtyPaint);
    }
    bool ClipChildren() const { return ClipChildrenFlag; }
    void SetClipChildren(bool clip) {
        ClipChildrenFlag = clip;
        MarkDirty(DirtyPaint);
    }
    bool IsHitTransparent() const { return HitTransparentFlag; }
    void SetHitTransparent(bool transparent) { HitTransparentFlag = transparent; }

    bool IsHovered() const { return HoveredFlag; }
    bool IsPressed() const { return PressedFlag; }
    void SetHovered(bool hovered);
    void SetPressed(bool pressed);
    bool HasFocus() const { return FocusedFlag; }
    void SetFocusFlag(bool focused) { FocusedFlag = focused; }

    void SetPaintCallback(PaintCallback callback) { PaintCallbackValue = std::move(callback); }

    virtual void OnPaint(Painter& painter);
    virtual void PaintChildren(Painter& painter);
    void PaintTree(Painter& painter);
    virtual bool OnEvent(const Event& event, UiContext& context);
    virtual bool OnCaptureEvent(const Event& event, UiContext& context);
    virtual void OnFocusChanged(bool focused);
    virtual void OnAfterLayout() {}
    virtual Size MeasureContent(float maxWidth, bool constrained);
    virtual bool HasMeasure() const { return false; }
    virtual AccessibleInfo Accessibility() const;

    std::vector<Widget*> ChildWidgets();
    virtual std::vector<Widget*> HitChildren();

    struct MeasureEnv {
        rendering::text::TextSystem* Text = nullptr;
        const Theme* ThemePtr = nullptr;
        float Scale = 1.0f;
        rendering::text::FontId Font{};
    };
    void SetMeasureEnv(const MeasureEnv& env) { MeasureEnvValue = env; }
    const MeasureEnv& GetMeasureEnv() const { return MeasureEnvValue; }

protected:
    void MarkSelfLayoutDirty() { MarkDirty(DirtyLayout | DirtyPaint); }

private:
    Style StyleValue;
    YogaNode YogaValue;
    Rect BoundsValue;
    bool FocusableFlag = false;
    bool ClipChildrenFlag = false;
    bool HitTransparentFlag = false;
    bool HoveredFlag = false;
    bool PressedFlag = false;
    bool FocusedFlag = false;
    MeasureEnv MeasureEnvValue;
    PaintCallback PaintCallbackValue;
};

Widget* AsWidget(Object* object);
const Widget* AsWidget(const Object* object);

} // namespace ui
} // namespace modusui

namespace modusui {

using ::modusui::ui::AccessibleInfo;
using ::modusui::ui::AccessibleRole;
using ::modusui::ui::AsWidget;
using ::modusui::ui::Painter;
using ::modusui::ui::Widget;

} // namespace modusui
