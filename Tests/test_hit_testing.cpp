#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <doctest/doctest.h>

#include <memory>

using namespace modusui;

namespace {

Point CenterOf(const Rect& bounds) {
    return {bounds.X + bounds.W * 0.5f, bounds.Y + bounds.H * 0.5f};
}

} // namespace

TEST_CASE("Click and hover hit button at its bounds after scaled render") {
    UiContext context;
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
