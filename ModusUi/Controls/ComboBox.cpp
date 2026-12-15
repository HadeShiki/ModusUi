#include "ComboBox.hpp"

#include "Button.hpp"
#include "ControlPaint.hpp"
#include "Panel.hpp"
#include "Popup.hpp"
#include "../UI/Widget/UiContext.hpp"

#include <algorithm>

namespace modusui::controls {

void ComboBox::SetSelectedIndex(int index) {
    const int clamped =
        ItemList.empty() ? -1 : std::clamp(index, 0, static_cast<int>(ItemList.size()) - 1);
    if (clamped == SelectedIndexValue) {
        return;
    }
    SelectedIndexValue = clamped;
    MarkDirty(DirtyPaint | DirtyText);
    if (SelectedCallback && SelectedIndexValue >= 0) {
        SelectedCallback(SelectedIndexValue, ItemList[static_cast<std::size_t>(SelectedIndexValue)]);
    }
}

void ComboBox::OnPaint(Painter& painter) {
    const ResolvedStyle resolved =
        ResolveTextField(painter.Theme(), SizeValue, VisualStatesOf(*this), GetStyle());
    PaintResolved(painter, *this, resolved);
    const Rect bounds = ContentBounds();
    const std::string text = SelectedText();
    if (!text.empty()) {
        auto layout = painter.LayoutText(text, resolved.Text, FontForStyle(painter, resolved.Text),
                                         0.0f, rendering::text::TextAlignment::Left, false);
        const float offsetY =
            std::max(0.0f, (bounds.H - layout->Height / painter.Scale()) * 0.5f);
        painter.DrawTextLayout(*layout, {bounds.X, bounds.Y + offsetY}, resolved.Foreground);
    }
    const float chevron = resolved.ChevronSize;
    const Point tip{bounds.Right() - chevron - 3.0f, bounds.Y + bounds.H * 0.5f};
    painter.DrawLine({tip.X - chevron, tip.Y - chevron * 0.4f}, {tip.X, tip.Y + chevron * 0.6f},
                     resolved.Stroke, resolved.MutedForeground);
    painter.DrawLine({tip.X, tip.Y + chevron * 0.6f}, {tip.X + chevron, tip.Y - chevron * 0.4f},
                     resolved.Stroke, resolved.MutedForeground);
}

bool ComboBox::OnEvent(const Event& event, UiContext& context) {
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button == 0 && !button->Down && IsPressed() &&
            Bounds().Contains(button->Position)) {
            auto popup = std::make_unique<Popup>();
            auto& list = popup->Add<Panel>();
            list.MutableStyle().Direction = FlexDirection::Column;
            list.MutableStyle().Width = Length::Px(Bounds().W);
            for (std::size_t i = 0; i < ItemList.size(); ++i) {
                auto& itemButton = list.Add<Button>(ItemList[i]);
                itemButton.SetVariant(ButtonVariant::Ghost);
                itemButton.MutableStyle().AlignSelf = AlignItems::Stretch;
                const int index = static_cast<int>(i);
                itemButton.OnClick([this, index, &context]() {
                    SetSelectedIndex(index);
                    context.ClosePopup();
                });
            }
            Style& popupStyle = popup->MutableStyle();
            popupStyle.Position = PositionKind::Absolute;
            popupStyle.Width = Length::Px(Bounds().W);
            context.ShowPopup(std::move(popup), {Bounds().X, Bounds().Y + Bounds().H + 2.0f});
            return true;
        }
        return button->Button == 0 && button->Down && Bounds().Contains(button->Position);
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (!HasFocus() || key->Action == KeyRelease || ItemList.empty()) {
            return false;
        }
        if (key->Code == Key::Down) {
            SetSelectedIndex(std::min(SelectedIndexValue + 1, static_cast<int>(ItemList.size()) - 1));
            return true;
        }
        if (key->Code == Key::Up) {
            SetSelectedIndex(std::max(SelectedIndexValue - 1, 0));
            return true;
        }
    }
    return false;
}

Size ComboBox::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    Theme fallback;
    const Theme& theme = env.ThemePtr != nullptr ? *env.ThemePtr : fallback;
    const ResolvedStyle resolved =
        ResolveTextField(theme, SizeValue, VisualStatesOf(*this), GetStyle());
    const Edges padding = PaddingOr(*this, resolved.Padding);
    float textWidth = 0.0f;
    const std::string text = SelectedText();
    if (env.Text != nullptr && !text.empty()) {
        auto params = MakeLayoutParamsEnv(*this, resolved.Text, 0.0f, false);
        auto layout = env.Text->Layout(text, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
    }
    float width = std::max(textWidth + padding.Horizontal() + resolved.ChevronSize * 2.0f + 16.0f, 140.0f);
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    const float textHeight = resolved.Text.Size * resolved.Text.LineHeight;
    return {width, std::max(textHeight + padding.Vertical(), resolved.MinHeight)};
}

AccessibleInfo ComboBox::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Button;
    info.Label = SelectedText();
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
