#pragma once

#include "../../Core/Event/Event.hpp"
#include "../../Core/Memory/FrameAllocator.hpp"
#include "../../Core/Memory/PoolAllocator.hpp"
#include "../../Core/Memory/ResourceAllocator.hpp"
#include "../../Core/Object/Object.hpp"
#include "../../Core/Reflection/TypeRegistry.hpp"
#include "../../Platform/Common/IPlatformWindow.hpp"
#include "../../Rendering/Compositor/Compositor.hpp"
#include "../../Rendering/Text/TextSystem.hpp"
#include "../../Themes/Theme.hpp"
#include "../Animation/Animation.hpp"
#include "../Event/FocusManager.hpp"
#include "../Layout/AutoSize.hpp"
#include "Widget.hpp"

#include <functional>
#include <memory>
#include <vector>

namespace modusui {

class UiContext {
public:
    UiContext();
    explicit UiContext(Theme theme);
    UiContext(const UiContext&) = delete;
    UiContext& operator=(const UiContext&) = delete;

    Theme& MutableTheme() { return ThemeValue; }
    void SetTheme(Theme theme);
    const Theme& GetTheme() const { return ThemeValue; }
    rendering::text::TextSystem& Text() { return TextSystemValue; }
    rendering::text::FontId DefaultFont() { return TextSystemValue.DefaultFont(); }
    TypeRegistry& Registry() { return RegistryValue; }
    FrameAllocator& FrameAlloc() { return FrameValue; }
    ArenaAllocator& ArenaAlloc() { return ArenaValue; }
    ResourceAllocator& Resources() { return ResourcesValue; }
    ui::FocusManager& Focus() { return FocusValue; }
    rendering::Compositor& GetCompositor() { return CompositorValue; }

    platform::IClipboard* GetClipboard() const { return ClipboardValue; }
    void SetClipboard(platform::IClipboard* clipboard) { ClipboardValue = clipboard; }

    void SetRoot(std::unique_ptr<ui::Widget> root);
    ui::Widget* RootWidget() { return ContentRoot; }
    ui::Widget* InternalRoot() { return InternalRootWidget; }

    void ShowPopup(std::unique_ptr<ui::Widget> popup, Point at);
    void ClosePopup();
    bool HasPopup() const { return PopupWidget != nullptr; }
    ui::Widget* Popup() { return PopupWidget; }

    void HandleEvent(const Event& event);
    void LayoutIfNeeded(Size logicalSize);
    bool NeedsLayout() const;
    bool NeedsPaint() const;
    bool IsAnimating() const { return !Animations.empty(); }
    bool TickAnimations(double deltaSeconds);
    void AddAnimation(std::unique_ptr<ui::Animation> animation);
    void Render(rendering::rhi::RhiDevice& device, rendering::rhi::RhiSwapchain* swapchain,
                double timeSeconds, Size logicalSize, float scale);
    void RequestRepaint();

    float ContentScale() const { return ContentScaleValue; }
    Size LogicalSize() const { return LastLogicalSize; }
    Size LayoutSize() const { return LastLayoutSize; }
    float AutoScale() const { return AutoSizeStateValue.Scale; }
    ui::SizeClass SizeClass() const { return AutoSizeStateValue.Class; }
    const ui::AutoSizeSettings& GetAutoSizeSettings() const { return AutoSizeSettingsValue; }
    void SetAutoSizeSettings(const ui::AutoSizeSettings& settings);
    std::function<void(ui::SizeClass)> OnSizeClassChanged;
    double TimeSeconds() const { return TimeValue; }

    std::function<void(const std::vector<std::string>&)> OnDropFiles;

private:
    bool DeliverToTarget(const std::vector<ui::Widget*>& path, const Event& event);
    bool DeliverToChain(ui::Widget* target, const Event& event);
    std::vector<ui::Widget*> PathTo(ui::Widget* target);
    bool SearchHit(ui::Widget* widget, Point point, std::vector<ui::Widget*>& path);
    void RegisterBuiltinTypes();
    void SyncYogaRecursive(ui::Widget* widget);
    void PullLayoutRecursive(ui::Widget* widget, Point parentOffset);
    void ClearPaintRecursive(ui::Widget* widget);
    void ClearLayoutRecursive(ui::Widget* widget);
    void DispatchEvent(const Event& event);
    void ProcessPendingPopupClose();
    bool IsInPopupTree(ui::Widget* widget);
    float EffectiveScale() const { return ContentScaleValue * AutoSizeStateValue.Scale; }
    Size LayoutViewportSize() const;
    void UpdateAutoSize();
    void InvalidateThemeTree();

    Theme ThemeValue;
    TypeRegistry RegistryValue;
    rendering::text::TextSystem TextSystemValue;
    rendering::Compositor CompositorValue;
    ui::FocusManager FocusValue;
    FrameAllocator FrameValue;
    ArenaAllocator ArenaValue;
    ResourceAllocator ResourcesValue;
    platform::IClipboard* ClipboardValue = nullptr;

    std::unique_ptr<ui::Widget> InternalRootOwned;
    ui::Widget* InternalRootWidget = nullptr;
    ui::Widget* ContentRoot = nullptr;
    ui::Widget* OverlayWidget = nullptr;
    ui::Widget* PopupWidget = nullptr;
    bool PopupClosePending = false;

    std::vector<std::unique_ptr<ui::Animation>> Animations;
    Size LastLogicalSize{0.0f, 0.0f};
    Size LastLayoutSize{0.0f, 0.0f};
    float ContentScaleValue = 1.0f;
    ui::AutoSizeSettings AutoSizeSettingsValue;
    ui::AutoSizeState AutoSizeStateValue;
    bool AutoSizeInitialized = false;
    bool ThemeUserSet = false;
    double TimeValue = 0.0;
    ui::Widget* HoveredWidget = nullptr;
    ui::Widget* PressedWidget = nullptr;
    ui::Widget* CaptureWidget = nullptr;
};

} // namespace modusui
