#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Debug/Stats.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <doctest/doctest.h>

#include <memory>

using namespace modusui;

TEST_CASE("Yoga layout assigns bounds to a row") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    Panel& panel = *root;
    panel.MutableStyle().Direction = FlexDirection::Row;
    auto& left = panel.Add<Panel>();
    left.MutableStyle().Width = Length::Px(100.0f);
    auto& right = panel.Add<Panel>();
    right.MutableStyle().FlexGrow = 1.0f;
    context.SetRoot(std::move(root));

    context.LayoutIfNeeded({400.0f, 200.0f});
    REQUIRE(left.Bounds().W == doctest::Approx(100.0f));
    REQUIRE(right.Bounds().W == doctest::Approx(300.0f));
    REQUIRE(right.Bounds().X == doctest::Approx(100.0f));
}

TEST_CASE("Button click fires through event dispatch") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    root->MutableStyle().Padding = {10.0f, 10.0f, 10.0f, 10.0f};
    bool clicked = false;
    auto& button = root->Add<Button>("Push");
    button.OnClick([&clicked]() { clicked = true; });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    const Rect bounds = button.Bounds();
    REQUIRE(bounds.W > 0.0f);
    const Point center{bounds.X + bounds.W * 0.5f, bounds.Y + bounds.H * 0.5f};
    context.HandleEvent(MouseButtonEvent{center, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{center, 0, false, 0});
    REQUIRE(clicked);
}

TEST_CASE("Tab moves focus between focusable controls") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& first = root->Add<Button>("First");
    auto& second = root->Add<Button>("Second");
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    context.HandleEvent(KeyEvent{Key::Tab, KeyPress, 0});
    REQUIRE(context.Focus().Focused() == &first);
    context.HandleEvent(KeyEvent{Key::Tab, KeyPress, 0});
    REQUIRE(context.Focus().Focused() == &second);
}

TEST_CASE("Dirty flags: paint-only frame skips layout") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& label = root->Add<Label>("hello");
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});
    REQUIRE_FALSE(context.NeedsLayout());

    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 400, 200);
    debug::MutableStats().ResetFrame();
    context.Render(device, swapchain, 0.0, {400.0f, 200.0f}, 1.0f);
    const long layoutCalls = debug::GetStats().LayoutCalls;
    REQUIRE(layoutCalls == 0);

    debug::MutableStats().ResetFrame();
    label.SetStyle(label.GetStyle());
    REQUIRE_FALSE(context.NeedsLayout() == false);
}

TEST_CASE("VirtualListView only instantiates visible rows") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    auto& list = root->Add<VirtualListView>();
    list.SetItemCount(10000);
    list.SetRowHeight(28.0f);
    list.MutableStyle().Height = Length::Px(150.0f);
    list.SetRowFactory([]() -> std::unique_ptr<Widget> {
        auto rowPanel = std::make_unique<Panel>();
        rowPanel->Add<Label>("");
        return rowPanel;
    });
    list.SetRowBinder([](Widget& rowWidget, int index) {
        auto* panel = dynamic_cast<Panel*>(&rowWidget);
        if (panel != nullptr && !panel->ChildWidgets().empty()) {
            if (auto* label = dynamic_cast<Label*>(panel->ChildWidgets().front())) {
                label->SetText("Row " + std::to_string(index));
            }
        }
    });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 400.0f});
    REQUIRE(list.InstantiatedRowCount() > 0);
    REQUIRE(list.InstantiatedRowCount() < 40);
}
