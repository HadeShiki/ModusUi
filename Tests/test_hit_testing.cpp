#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Debug/DebugOverlay.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <doctest/doctest.h>

#include <memory>

using namespace modusui;

namespace {

Point CenterOf(const Rect& bounds) {
    return {bounds.X + bounds.W * 0.5f, bounds.Y + bounds.H * 0.5f};
}

void ClickAt(UiContext& context, Point point) {
    context.HandleEvent(MouseButtonEvent{point, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{point, 0, false, 0});
}

} // namespace

TEST_CASE("Click and hover hit button at its bounds after scaled render") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    bool clicked = false;
    auto& button = root->Add<Button>("Push");
    button.OnClick([&clicked]() { clicked = true; });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 600, 300);
    context.Render(device, swapchain, 0.0, {400.0f, 200.0f}, 1.5f);

    const Point center = CenterOf(button.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(button.IsHovered());

    context.HandleEvent(MouseButtonEvent{center, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{center, 0, false, 0});
    REQUIRE(clicked);
}

TEST_CASE("Button inside ScrollView stays clickable at shifted bounds after wheel scroll") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    root->MutableStyle().Height = Length::Px(200.0f);
    auto& scroll = root->Add<ScrollView>();
    scroll.MutableStyle().FlexGrow = 1.0f;
    auto content = std::make_unique<Panel>();
    auto& contentRef = *content;
    bool clicked = false;
    contentRef.Add<Panel>().MutableStyle().Height = Length::Px(300.0f);
    auto& button = contentRef.Add<Button>("Deep");
    button.OnClick([&clicked]() { clicked = true; });
    scroll.SetContent(std::move(content));
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    REQUIRE(button.Bounds().Y == doctest::Approx(300.0f));
    REQUIRE(scroll.Bounds().H == doctest::Approx(200.0f));

    context.HandleEvent(MouseWheelEvent{{200.0f, 100.0f}, 0.0f, -20.0f});
    REQUIRE(button.Bounds().Y < 300.0f);
    REQUIRE(button.Bounds().Y >= 0.0f);

    const Point center = CenterOf(button.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(button.IsHovered());
    context.HandleEvent(MouseButtonEvent{center, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{center, 0, false, 0});
    REQUIRE(clicked);
}

TEST_CASE("VirtualListView row children receive bounds inside the row") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& list = root->Add<VirtualListView>();
    list.SetItemCount(100);
    list.SetRowHeight(28.0f);
    list.MutableStyle().Height = Length::Px(150.0f);
    list.SetRowFactory([]() -> std::unique_ptr<Widget> {
        auto rowPanel = std::make_unique<Panel>();
        rowPanel->MutableStyle().Padding = {10.0f, 4.0f, 10.0f, 4.0f};
        rowPanel->Add<Label>("row");
        return rowPanel;
    });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 400.0f});

    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 400, 400);
    context.Render(device, swapchain, 0.0, {400.0f, 400.0f}, 1.0f);

    REQUIRE_FALSE(list.HitChildren().empty());
    for (Widget* row : list.HitChildren()) {
        REQUIRE_FALSE(row->ChildWidgets().empty());
        const Rect rowBounds = row->Bounds();
        REQUIRE(rowBounds.W > 0.0f);
        for (Widget* child : row->ChildWidgets()) {
            const Rect childBounds = child->Bounds();
            REQUIRE(childBounds.W > 0.0f);
            REQUIRE(childBounds.X >= rowBounds.X);
            REQUIRE(childBounds.Y >= rowBounds.Y);
            REQUIRE(childBounds.Right() <= rowBounds.Right() + 0.01f);
            REQUIRE(childBounds.Bottom() <= rowBounds.Bottom() + 0.01f);
        }
    }
}

TEST_CASE("ComboBox opens popup on click and selects item") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& combo = root->Add<ComboBox>();
    combo.SetItems({"Alpha", "Beta"});
    combo.SetSelectedIndex(1);
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 300.0f});

    const Point center = CenterOf(combo.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(combo.IsHovered());
    ClickAt(context, center);
    REQUIRE(context.HasPopup());

    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 400, 300);
    context.Render(device, swapchain, 0.0, {400.0f, 300.0f}, 1.0f);

    Widget* popup = context.Popup();
    REQUIRE(popup != nullptr);
    REQUIRE_FALSE(popup->ChildWidgets().empty());
    Widget* list = popup->ChildWidgets().front();
    REQUIRE_FALSE(list->ChildWidgets().empty());
    auto* firstItem = dynamic_cast<Button*>(list->ChildWidgets().front());
    REQUIRE(firstItem != nullptr);
    REQUIRE(firstItem->Bounds().W > 0.0f);

    ClickAt(context, CenterOf(firstItem->Bounds()));
    REQUIRE(combo.SelectedIndex() == 0);
    REQUIRE_FALSE(context.HasPopup());
}

TEST_CASE("Tabs header button click switches visible content") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& tabs = root->Add<Tabs>();
    tabs.MutableStyle().Height = Length::Px(110.0f);
    auto first = std::make_unique<Panel>();
    Panel* firstPtr = first.get();
    auto second = std::make_unique<Panel>();
    Panel* secondPtr = second.get();
    tabs.AddTab("One", std::move(first));
    tabs.AddTab("Two", std::move(second));
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    REQUIRE(firstPtr->IsVisible());
    REQUIRE_FALSE(secondPtr->IsVisible());

    REQUIRE_FALSE(tabs.ChildWidgets().empty());
    Widget* header = tabs.ChildWidgets().front();
    REQUIRE(header->ChildWidgets().size() == 2);
    Widget* secondTab = header->ChildWidgets().at(1);
    REQUIRE(secondTab->Bounds().W > 0.0f);

    const Point center = CenterOf(secondTab->Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(secondTab->IsHovered());
    ClickAt(context, center);

    REQUIRE_FALSE(firstPtr->IsVisible());
    REQUIRE(secondPtr->IsVisible());
}

TEST_CASE("CheckBox and Slider respond to hover then click at same point") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& check = root->Add<CheckBox>("Enable");
    auto& slider = root->Add<Slider>();
    slider.SetRange(0.0, 100.0);
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    const Point checkCenter = CenterOf(check.Bounds());
    context.HandleEvent(MousePositionEvent{checkCenter});
    REQUIRE(check.IsHovered());
    REQUIRE_FALSE(check.IsChecked());
    ClickAt(context, checkCenter);
    REQUIRE(check.IsChecked());

    const Point sliderRight{slider.Bounds().Right() - 4.0f,
                            slider.Bounds().Y + slider.Bounds().H * 0.5f};
    context.HandleEvent(MousePositionEvent{sliderRight});
    REQUIRE(slider.IsHovered());
    REQUIRE(slider.Value() == doctest::Approx(0.0));
    ClickAt(context, sliderRight);
    REQUIRE(slider.Value() > 90.0);
}

TEST_CASE("Disabled button does not hover or click") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    bool clicked = false;
    auto& button = root->Add<Button>("Off");
    button.SetEnabled(false);
    button.OnClick([&clicked]() { clicked = true; });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    const Point center = CenterOf(button.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE_FALSE(button.IsHovered());
    ClickAt(context, center);
    REQUIRE_FALSE(clicked);
}

TEST_CASE("Hit-transparent overlay does not block button beneath") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    bool clicked = false;
    auto& button = root->Add<Button>("Under");
    button.OnClick([&clicked]() { clicked = true; });
    auto overlay = std::make_unique<debug::DebugOverlay>();
    overlay->MutableStyle().Width = Length::Px(360.0f);
    overlay->MutableStyle().Height = Length::Px(120.0f);
    root->AddChildWidget(std::move(overlay));
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 300.0f});

    const Point center = CenterOf(button.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(button.IsHovered());
    ClickAt(context, center);
    REQUIRE(clicked);
}

TEST_CASE("Resize event derives render scale from framebuffer ratio") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    context.HandleEvent(ResizeEvent{{400.0f, 200.0f}, {400.0f, 200.0f}, 1.25f});
    REQUIRE(context.ContentScale() == doctest::Approx(1.0f));

    context.HandleEvent(ResizeEvent{{400.0f, 200.0f}, {800.0f, 400.0f}, 1.25f});
    REQUIRE(context.ContentScale() == doctest::Approx(2.0f));
}

TEST_CASE("TextBox click focuses and accepts typed input") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& box = root->Add<TextBox>();
    box.SetPlaceholder("Name");
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    const Point center = CenterOf(box.Bounds());
    context.HandleEvent(MousePositionEvent{center});
    REQUIRE(box.IsHovered());
    ClickAt(context, center);
    REQUIRE(context.Focus().Focused() == &box);

    context.HandleEvent(CharEvent{static_cast<unsigned int>('a')});
    REQUIRE(box.Text() == "a");
}
