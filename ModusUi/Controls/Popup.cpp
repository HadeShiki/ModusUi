#include "Popup.hpp"

#include "Button.hpp"
#include "ControlPaint.hpp"
#include "../UI/Widget/UiContext.hpp"

#include <algorithm>

namespace modusui::controls {

Widget& Popup::SetContent(std::unique_ptr<Widget> content) {
    Widget& ref = *content;
    ContentWidget = &ref;
    ref.MutableStyle().FlexGrow = 1.0f;
    AddChildWidget(std::move(content));
    return ref;
}

void Popup::OnPaint(Painter& painter) {
    painter.DropShadow(Bounds(), painter.Theme().Radius.Medium, Color::Black());
    PaintBackground(painter, *this, painter.Theme().Colors.Surface);
    PaintBorderOnly(painter, *this, painter.Theme().Colors.Border, painter.Theme().Borders.Width);
    Widget::OnPaint(painter);
}

void Menu::AddItem(std::string label, std::function<void()> callback) {
    auto& button = Add<Button>(label);
    button.SetVariant(ButtonVariant::Ghost);
    Style& style = button.MutableStyle();
    style.AlignSelf = AlignItems::Stretch;
    style.Margin = {4.0f, 2.0f, 4.0f, 2.0f};
    button.OnClick([callback]() {
        if (callback) {
            callback();
        }
    });
}

void Menu::Show(UiContext& context, Point at) {
    Style& style = MutableStyle();
    style.Position = PositionKind::Absolute;
    style.InsetLeft = at.X;
    style.InsetTop = at.Y;
    style.Padding = {0.0f, 4.0f, 0.0f, 4.0f};
    context.ShowPopup(std::unique_ptr<Widget>(this), at);
}

AccessibleInfo Menu::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::Menu;
    return info;
}

} // namespace modusui::controls
