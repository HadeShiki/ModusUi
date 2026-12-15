#include "../../UI/Widget/UiContext.hpp"

#include "../../Controls/Button.hpp"
#include "../../Controls/Label.hpp"
#include "../../Controls/TextBox.hpp"
#include "../../Debug/Stats.hpp"
#include "../../UI/Widget/Widget.hpp"

#include <algorithm>
#include <cmath>

namespace modusui {
namespace {

using ui::Widget;

void WalkWidgets(Widget* widget, const std::function<void(Widget&)>& fn) {
    if (widget == nullptr) {
        return;
    }
    fn(*widget);
    for (Widget* child : widget->ChildWidgets()) {
        WalkWidgets(child, fn);
    }
}

} // namespace

UiContext::UiContext() : UiContext(Theme::Dark()) {
    ThemeUserSet = false;
}

UiContext::UiContext(Theme theme) : ThemeValue(std::move(theme)) {
    ThemeUserSet = true;
    TextSystemValue.LoadDefaultFont();
    const rendering::text::FontId defaultFont = TextSystemValue.DefaultFont();
    if (defaultFont.Valid()) {
        TextSystemValue.RegisterFont("sans", defaultFont);
        if (!TextSystemValue.HasRegisteredFont("sans#Regular")) {
            TextSystemValue.RegisterFont("sans#Regular", defaultFont);
        }
        if (!TextSystemValue.HasRegisteredFont("sans#Medium")) {
            TextSystemValue.RegisterFont("sans#Medium", defaultFont);
        }
        if (!TextSystemValue.HasRegisteredFont("sans#Bold")) {
            TextSystemValue.RegisterFont("sans#Bold", defaultFont);
        }
    }
    RegisterBuiltinTypes();

    InternalRootOwned = std::make_unique<Widget>();
    InternalRootWidget = InternalRootOwned.get();
    InternalRootWidget->SetName("ModusUiRoot");
    InternalRootWidget->SetPaintCallback([this](ui::Painter& painter, ui::Widget& widget) {
        painter.FillRect(widget.Bounds(), ThemeValue.Colors.Background);
    });

    auto overlay = std::make_unique<Widget>();
    OverlayWidget = overlay.get();
    OverlayWidget->SetName("Overlay");
    OverlayWidget->SetHitTransparent(true);
    Style& overlayStyle = OverlayWidget->MutableStyle();
    overlayStyle.Position = PositionKind::Absolute;
    overlayStyle.InsetLeft = 0.0f;
    overlayStyle.InsetTop = 0.0f;
    overlayStyle.InsetRight = 0.0f;
    overlayStyle.InsetBottom = 0.0f;
    InternalRootWidget->AddChildWidget(std::move(overlay));
}

void UiContext::InvalidateThemeTree() {
    WalkWidgets(InternalRootWidget, [](Widget& widget) {
        widget.MarkDirty(DirtyAll);
        widget.Yoga().MarkDirty();
    });
    RequestRepaint();
}

void UiContext::SetTheme(Theme theme) {
    ThemeValue = std::move(theme);
    ThemeUserSet = true;
    InvalidateThemeTree();
}

void UiContext::SetAutoSizeSettings(const ui::AutoSizeSettings& settings) {
    AutoSizeSettingsValue = settings;
    UpdateAutoSize();
    if (InternalRootWidget != nullptr) {
        InternalRootWidget->MarkDirty(DirtyLayout | DirtyPaint);
    }
}

Size UiContext::LayoutViewportSize() const {
    if (LastLogicalSize.W <= 0.0f || LastLogicalSize.H <= 0.0f || AutoSizeStateValue.Scale <= 0.0f) {
        return {0.0f, 0.0f};
    }
    return {LastLogicalSize.W / AutoSizeStateValue.Scale,
            LastLogicalSize.H / AutoSizeStateValue.Scale};
}

void UiContext::UpdateAutoSize() {
    const ui::AutoSizeState next = ui::ComputeAutoSize(LastLogicalSize, AutoSizeSettingsValue);
    const bool scaleChanged = std::abs(next.Scale - AutoSizeStateValue.Scale) > 0.001f;
    bool classChanged = next.Class != AutoSizeStateValue.Class;
    if (!AutoSizeInitialized && LastLogicalSize.W > 0.0f) {
        AutoSizeInitialized = true;
        classChanged = true;
    }
    AutoSizeStateValue = next;
    if (scaleChanged) {
        if (HoveredWidget != nullptr) {
            HoveredWidget->SetHovered(false);
            HoveredWidget = nullptr;
        }
        PressedWidget = nullptr;
        CaptureWidget = nullptr;
    }
    if (classChanged) {
        if (AutoSizeSettingsValue.Enabled && AutoSizeSettingsValue.AutoDensity && !ThemeUserSet) {
            ThemeValue = Theme::Create(ThemeValue.Kind, ui::DensityForSizeClass(next.Class));
            InvalidateThemeTree();
        }
        if (OnSizeClassChanged) {
            OnSizeClassChanged(next.Class);
        }
    }
}

void UiContext::RegisterBuiltinTypes() {
    TypeInfo objectInfo;
    objectInfo.Name = "Object";
    objectInfo.Properties.push_back({"Name", PropertyType::String,
                                     [](const Object& obj) { return PropertyValue(obj.Name()); },
                                     [](Object& obj, const PropertyValue& value) {
                                         obj.SetName(std::get<std::string>(value));
                                     }});
    objectInfo.Properties.push_back({"Visible", PropertyType::Bool,
                                     [](const Object& obj) { return PropertyValue(obj.IsVisible()); },
                                     [](Object& obj, const PropertyValue& value) {
                                         obj.SetVisible(std::get<bool>(value));
                                     }});
    objectInfo.Properties.push_back({"Enabled", PropertyType::Bool,
                                     [](const Object& obj) { return PropertyValue(obj.IsEnabled()); },
                                     [](Object& obj, const PropertyValue& value) {
                                         obj.SetEnabled(std::get<bool>(value));
                                     }});
    RegistryValue.Register(objectInfo);

    TypeInfo labelInfo;
    labelInfo.Name = "Label";
    labelInfo.BaseName = "Widget";
    labelInfo.Properties.push_back({"Text", PropertyType::String,
                                    [](const Object& obj) {
                                        return PropertyValue(
                                            static_cast<const controls::Label&>(obj).Text());
                                    },
                                    [](Object& obj, const PropertyValue& value) {
                                        static_cast<controls::Label&>(obj).SetText(
                                            std::get<std::string>(value));
                                    }});
    RegistryValue.Register(labelInfo);

    TypeInfo buttonInfo;
    buttonInfo.Name = "Button";
    buttonInfo.BaseName = "Widget";
    buttonInfo.Properties.push_back({"Text", PropertyType::String,
                                     [](const Object& obj) {
                                         return PropertyValue(
                                             static_cast<const controls::Button&>(obj).Text());
                                     },
                                     [](Object& obj, const PropertyValue& value) {
                                         static_cast<controls::Button&>(obj).SetText(
                                             std::get<std::string>(value));
                                     }});
    RegistryValue.Register(buttonInfo);

    TypeInfo textBoxInfo;
    textBoxInfo.Name = "TextBox";
    textBoxInfo.BaseName = "Widget";
    textBoxInfo.Properties.push_back({"Text", PropertyType::String,
                                      [](const Object& obj) {
                                          return PropertyValue(
                                              static_cast<const controls::TextBox&>(obj).Text());
                                      },
                                      [](Object& obj, const PropertyValue& value) {
                                          static_cast<controls::TextBox&>(obj).SetText(
                                              std::get<std::string>(value));
                                      }});
    RegistryValue.Register(textBoxInfo);
}

void UiContext::SetRoot(std::unique_ptr<ui::Widget> root) {
    if (ContentRoot != nullptr) {
        InternalRootWidget->RemoveChildWidget(ContentRoot);
        ContentRoot = nullptr;
    }
    Widget* raw = root.get();
    ContentRoot = raw;
    raw->MutableStyle().FlexGrow = 1.0f;
    std::size_t insertIndex = InternalRootWidget->MutableChildren().size();
    for (std::size_t i = 0; i < InternalRootWidget->MutableChildren().size(); ++i) {
        if (InternalRootWidget->MutableChildren()[i].get() == OverlayWidget) {
            insertIndex = i;
            break;
        }
    }
    InternalRootWidget->InsertChildWidgetAt(std::move(root), insertIndex);
    InternalRootWidget->MarkDirty(DirtyAll);
}

void UiContext::ShowPopup(std::unique_ptr<ui::Widget> popup, Point at) {
    PopupClosePending = true;
    ProcessPendingPopupClose();
    PopupWidget = popup.get();
    Style& style = PopupWidget->MutableStyle();
    style.Position = PositionKind::Absolute;
    if (!style.InsetLeft.has_value()) {
        style.InsetLeft = at.X;
    }
    if (!style.InsetTop.has_value()) {
        style.InsetTop = at.Y;
    }
    OverlayWidget->AddChildWidget(std::move(popup));
    InternalRootWidget->MarkDirty(DirtyAll);
}

void UiContext::ClosePopup() {
    if (PopupWidget != nullptr) {
        PopupClosePending = true;
    }
}

bool UiContext::IsInPopupTree(ui::Widget* widget) {
    if (widget == nullptr || PopupWidget == nullptr) {
        return false;
    }
    for (ui::Widget* ancestor : PathTo(widget)) {
        if (ancestor == PopupWidget) {
            return true;
        }
    }
    return false;
}

void UiContext::ProcessPendingPopupClose() {
    if (!PopupClosePending) {
        return;
    }
    PopupClosePending = false;
    if (PopupWidget == nullptr) {
        return;
    }
    if (IsInPopupTree(HoveredWidget)) {
        HoveredWidget->SetHovered(false);
        HoveredWidget = nullptr;
    }
    if (IsInPopupTree(PressedWidget)) {
        PressedWidget->SetPressed(false);
        PressedWidget = nullptr;
    }
    if (IsInPopupTree(CaptureWidget)) {
        CaptureWidget = nullptr;
    }
    if (IsInPopupTree(FocusValue.Focused())) {
        FocusValue.SetFocused(nullptr);
    }
    Widget* popup = PopupWidget;
    PopupWidget = nullptr;
    OverlayWidget->RemoveChildWidget(popup);
    InternalRootWidget->MarkDirty(DirtyAll);
}

bool UiContext::NeedsLayout() const {
    return InternalRootWidget != nullptr && InternalRootWidget->IsDirty(DirtyLayout);
}

bool UiContext::NeedsPaint() const {
    return InternalRootWidget != nullptr && InternalRootWidget->IsDirty(DirtyPaint);
}

void UiContext::RequestRepaint() {
    if (InternalRootWidget != nullptr) {
        InternalRootWidget->MarkDirty(DirtyPaint);
    }
}

void UiContext::SyncYogaRecursive(Widget* widget) {
    if (widget == nullptr) {
        return;
    }
    Widget::MeasureEnv env;
    env.Text = &TextSystemValue;
    env.ThemePtr = &ThemeValue;
    env.Scale = EffectiveScale();
    env.Font = TextSystemValue.DefaultFont();
    widget->SetMeasureEnv(env);
    widget->SyncToYoga();
    for (Widget* child : widget->ChildWidgets()) {
        SyncYogaRecursive(child);
    }
}

void UiContext::PullLayoutRecursive(Widget* widget, Point parentOffset) {
    if (widget == nullptr) {
        return;
    }
    const Rect local = widget->Yoga().Layout();
    const Rect absolute{parentOffset.X + local.X, parentOffset.Y + local.Y, local.W, local.H};
    widget->SetLayoutBounds(absolute);
    for (Widget* child : widget->ChildWidgets()) {
        PullLayoutRecursive(child, {absolute.X, absolute.Y});
    }
}

void UiContext::ClearLayoutRecursive(Widget* widget) {
    if (widget == nullptr) {
        return;
    }
    widget->ClearDirty(static_cast<std::uint8_t>(DirtyStyle | DirtyLayout | DirtyChildren | DirtyText));
    for (Widget* child : widget->ChildWidgets()) {
        ClearLayoutRecursive(child);
    }
}

void UiContext::ClearPaintRecursive(Widget* widget) {
    if (widget == nullptr) {
        return;
    }
    widget->ClearDirty(DirtyPaint);
    for (Widget* child : widget->ChildWidgets()) {
        ClearPaintRecursive(child);
    }
}

void UiContext::LayoutIfNeeded(Size logicalSize) {
    if (InternalRootWidget == nullptr) {
        return;
    }
    if (logicalSize.W > 0.0f && logicalSize.H > 0.0f) {
        LastLogicalSize = logicalSize;
    }
    UpdateAutoSize();
    const Size layoutSize = LayoutViewportSize();
    const bool sizeChanged = layoutSize.W > 0.0f &&
                             (layoutSize.W != LastLayoutSize.W ||
                              layoutSize.H != LastLayoutSize.H);
    if (layoutSize.W > 0.0f && layoutSize.H > 0.0f) {
        LastLayoutSize = layoutSize;
    }
    if (!NeedsLayout() && !sizeChanged) {
        return;
    }
    SyncYogaRecursive(InternalRootWidget);
    if (LastLayoutSize.W > 0.0f && LastLayoutSize.H > 0.0f) {
        InternalRootWidget->Yoga().Calculate(LastLayoutSize.W, LastLayoutSize.H);
    }
    PullLayoutRecursive(InternalRootWidget, {0.0f, 0.0f});
    WalkWidgets(InternalRootWidget, [](Widget& widget) { widget.OnAfterLayout(); });
    ClearLayoutRecursive(InternalRootWidget);
}

bool UiContext::SearchHit(Widget* widget, Point point, std::vector<Widget*>& path) {
    if (widget == nullptr || !widget->IsVisible() || !widget->IsEnabled()) {
        return false;
    }
    const bool inside = widget->Bounds().Contains(point);
    if (!inside && !widget->IsHitTransparent()) {
        return false;
    }
    if (widget->ClipChildren() && !inside && !widget->IsHitTransparent()) {
        return false;
    }
    path.push_back(widget);
    std::vector<Widget*> children = widget->HitChildren();
    for (auto it = children.rbegin(); it != children.rend(); ++it) {
        if (SearchHit(*it, point, path)) {
            return true;
        }
    }
    if (inside && !widget->IsHitTransparent()) {
        return true;
    }
    path.pop_back();
    return false;
}

std::vector<Widget*> UiContext::PathTo(Widget* target) {
    std::vector<Widget*> path;
    for (Widget* current = target; current != nullptr; current = AsWidget(current->Parent())) {
        path.push_back(current);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

bool UiContext::DeliverToTarget(const std::vector<Widget*>& path, const Event& event) {
    if (path.empty()) {
        return false;
    }
    for (Widget* widget : path) {
        if (widget->OnCaptureEvent(event, *this)) {
            return true;
        }
    }
    Widget* target = path.back();
    if (target->OnEvent(event, *this)) {
        return true;
    }
    for (auto it = path.rbegin() + 1; it != path.rend(); ++it) {
        if ((*it)->OnEvent(event, *this)) {
            return true;
        }
    }
    return false;
}

bool UiContext::DeliverToChain(Widget* target, const Event& event) {
    if (target == nullptr) {
        return false;
    }
    return DeliverToTarget(PathTo(target), event);
}

void UiContext::HandleEvent(const Event& event) {
    DispatchEvent(event);
    ProcessPendingPopupClose();
}

void UiContext::DispatchEvent(const Event& event) {
    if (InternalRootWidget == nullptr) {
        return;
    }
    if (const auto* resize = std::get_if<ResizeEvent>(&event)) {
        if (resize->Logical.W > 0.0f) {
            LastLogicalSize = resize->Logical;
        }
        float renderScale = resize->Scale;
        if (resize->Logical.W > 0.0f && resize->Physical.W > 0.0f) {
            renderScale = resize->Physical.W / resize->Logical.W;
        }
        if (renderScale > 0.0f && std::abs(renderScale - ContentScaleValue) > 0.001f) {
            ContentScaleValue = renderScale;
            TextSystemValue.ClearCache();
            InternalRootWidget->MarkDirty(DirtyAll);
        } else if (renderScale > 0.0f) {
            ContentScaleValue = renderScale;
        }
        InternalRootWidget->MarkDirty(DirtyLayout | DirtyPaint);
        UpdateAutoSize();
        return;
    }
    if (const auto* drop = std::get_if<DropFilesEvent>(&event)) {
        if (OnDropFiles) {
            OnDropFiles(drop->Paths);
        }
        return;
    }
    Event mapped = event;
    const float autoScale = AutoSizeStateValue.Scale;
    if (AutoSizeSettingsValue.Enabled && autoScale > 0.0f &&
        std::abs(autoScale - 1.0f) > 0.0001f) {
        const auto divide = [autoScale](Point& point) {
            point.X /= autoScale;
            point.Y /= autoScale;
        };
        if (auto* pointer = std::get_if<MousePositionEvent>(&mapped)) {
            divide(pointer->Position);
        } else if (auto* pointer = std::get_if<MouseButtonEvent>(&mapped)) {
            divide(pointer->Position);
        } else if (auto* pointer = std::get_if<MouseWheelEvent>(&mapped)) {
            divide(pointer->Position);
        }
    }
    if (const auto* pos = std::get_if<MousePositionEvent>(&mapped)) {
        if (CaptureWidget != nullptr) {
            DeliverToChain(CaptureWidget, mapped);
            return;
        }
        std::vector<Widget*> path;
        Widget* target = nullptr;
        if (SearchHit(InternalRootWidget, pos->Position, path) && !path.empty()) {
            target = path.back();
        }
        if (target != HoveredWidget) {
            if (HoveredWidget != nullptr) {
                HoveredWidget->SetHovered(false);
            }
            HoveredWidget = target;
            if (HoveredWidget != nullptr) {
                HoveredWidget->SetHovered(true);
            }
        }
        if (target != nullptr) {
            DeliverToTarget(path, mapped);
        }
        return;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&mapped)) {
        if (button->Down) {
            std::vector<Widget*> path;
            Widget* target = nullptr;
            if (SearchHit(InternalRootWidget, button->Position, path) && !path.empty()) {
                target = path.back();
            }
            PressedWidget = target;
            if (target != nullptr) {
                target->SetPressed(true);
                CaptureWidget = target;
            }
            Widget* focusTarget = nullptr;
            for (auto it = path.rbegin(); it != path.rend(); ++it) {
                if ((*it)->IsFocusable()) {
                    focusTarget = *it;
                    break;
                }
            }
            FocusValue.SetFocused(focusTarget);
            if (HasPopup() && PopupWidget != nullptr) {
                bool inPopupTree = false;
                for (Widget* ancestor : PathTo(target)) {
                    if (ancestor == OverlayWidget || ancestor == PopupWidget) {
                        inPopupTree = true;
                    }
                }
                if (!inPopupTree) {
                    ClosePopup();
                }
            }
            if (target != nullptr) {
                DeliverToTarget(path, mapped);
            }
            return;
        }
        Widget* target = CaptureWidget != nullptr ? CaptureWidget : PressedWidget;
        const bool deliveredToCapture = target != nullptr && DeliverToChain(target, mapped);
        if (!deliveredToCapture) {
            std::vector<Widget*> path;
            if (SearchHit(InternalRootWidget, button->Position, path) && !path.empty()) {
                DeliverToTarget(path, mapped);
            }
        }
        if (PressedWidget != nullptr) {
            PressedWidget->SetPressed(false);
            PressedWidget = nullptr;
        }
        CaptureWidget = nullptr;
        return;
    }
    if (const auto* wheel = std::get_if<MouseWheelEvent>(&mapped)) {
        std::vector<Widget*> path;
        if (SearchHit(InternalRootWidget, wheel->Position, path) && !path.empty()) {
            DeliverToTarget(path, mapped);
        }
        return;
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (key->Code == Key::Tab && key->Action == KeyPress) {
            if ((key->Modifiers & ModShift) != 0) {
                FocusValue.FocusPrevious(InternalRootWidget);
            } else {
                FocusValue.FocusNext(InternalRootWidget);
            }
            return;
        }
        if (Widget* focused = FocusValue.Focused()) {
            DeliverToChain(focused, event);
        }
        return;
    }
    if (std::holds_alternative<CharEvent>(event)) {
        if (Widget* focused = FocusValue.Focused()) {
            DeliverToChain(focused, event);
        }
        return;
    }
    if (const auto* focus = std::get_if<FocusEvent>(&event)) {
        if (!focus->Focused) {
            FocusValue.SetFocused(nullptr);
        }
        InternalRootWidget->MarkDirty(DirtyPaint);
        return;
    }
}

bool UiContext::TickAnimations(double deltaSeconds) {
    bool anyActive = false;
    for (auto it = Animations.begin(); it != Animations.end();) {
        const bool stillRunning = (*it)->Tick(deltaSeconds);
        if (stillRunning) {
            anyActive = true;
            ++it;
        } else {
            it = Animations.erase(it);
        }
    }
    if (anyActive) {
        RequestRepaint();
    }
    return anyActive;
}

void UiContext::AddAnimation(std::unique_ptr<ui::Animation> animation) {
    Animations.push_back(std::move(animation));
    RequestRepaint();
}

void UiContext::Render(rendering::rhi::RhiDevice& device, rendering::rhi::RhiSwapchain* swapchain,
                       double timeSeconds, Size logicalSize, float scale) {
    ProcessPendingPopupClose();
    TimeValue = timeSeconds;
    if (scale > 0.0f) {
        ContentScaleValue = scale;
    }
    if (logicalSize.W > 0.0f && logicalSize.H > 0.0f) {
        LastLogicalSize = logicalSize;
    }
    LayoutIfNeeded(LastLogicalSize);
    if (InternalRootWidget == nullptr) {
        return;
    }
    TextSystemValue.SyncToDevice(device);
    CompositorValue.BeginFrame(EffectiveScale());
    CompositorValue.PushScissor({0.0f, 0.0f, LastLayoutSize.W, LastLayoutSize.H});
    ui::Painter painter(CompositorValue, TextSystemValue, ThemeValue, EffectiveScale(), timeSeconds);
    InternalRootWidget->PaintTree(painter);
    CompositorValue.PopScissor();
    const bool flushed = CompositorValue.Flush(device, swapchain);
    if (flushed) {
        ClearPaintRecursive(InternalRootWidget);
    }
    debug::MutableStats().GpuLiveBytes = device.GpuLiveBytes();
    debug::MutableStats().GpuPendingBytes = device.GpuPendingBytes();
}

} // namespace modusui
