#include "Tabs.hpp"

#include "Button.hpp"
#include "Panel.hpp"

namespace modusui::controls {

Tabs::Tabs() {
    SetName("Tabs");
    MutableStyle().Direction = FlexDirection::Column;
    auto& header = Add<Panel>();
    header.SetName("TabHeader");
    Style& headerStyle = header.MutableStyle();
    headerStyle.Direction = FlexDirection::Row;
    headerStyle.Height = Length::Px(36.0f);
    headerStyle.AlignItemsValue = AlignItems::Stretch;
    HeaderWidget = &header;

    auto& host = Add<Panel>();
    host.SetName("TabContent");
    host.MutableStyle().FlexGrow = 1.0f;
    ContentHost = &host;
}

void Tabs::AddTab(std::string title, std::unique_ptr<Widget> content) {
    const int index = static_cast<int>(TabButtons.size());
    auto& button = HeaderWidget->Add<Button>(title);
    button.SetVariant(ButtonVariant::Ghost);
    button.MutableStyle().Padding = {12.0f, 6.0f, 12.0f, 6.0f};
    button.OnClick([this, index]() { Select(index); });
    TabButtons.push_back(&button);

    Widget& contentRef = *content;
    ContentHost->AddChildWidget(std::move(content));
    contentRef.MutableStyle().FlexGrow = 1.0f;
    TabContents.push_back(&contentRef);
    if (Active < 0) {
        Active = index;
    }
    contentRef.SetVisible(index == Active);
    MarkDirty(DirtyChildren | DirtyLayout | DirtyPaint);
}

void Tabs::Select(int index) {
    if (index < 0 || index >= static_cast<int>(TabContents.size())) {
        return;
    }
    Active = index;
    for (std::size_t i = 0; i < TabContents.size(); ++i) {
        TabContents[i]->SetVisible(static_cast<int>(i) == index);
    }
    for (std::size_t i = 0; i < TabButtons.size(); ++i) {
        auto* button = dynamic_cast<Button*>(TabButtons[i]);
        if (button != nullptr) {
            button->SetVariant(static_cast<int>(i) == index ? ButtonVariant::Secondary
                                                            : ButtonVariant::Ghost);
        }
    }
    MarkDirty(DirtyLayout | DirtyPaint);
    if (TabChangedCallback) {
        TabChangedCallback(index);
    }
}

} // namespace modusui::controls
