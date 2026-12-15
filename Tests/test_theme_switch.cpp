#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <doctest/doctest.h>

#include <memory>

using namespace modusui;

TEST_CASE("SetTheme switches theme and invalidates layout") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    REQUIRE(context.GetTheme().Colors.Background == Theme::Dark().Colors.Background);
    auto root = std::make_unique<Panel>();
    auto& button = root->Add<Button>("Push");
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});
    REQUIRE_FALSE(context.NeedsLayout());
    const float comfortableHeight = button.Bounds().H;
    REQUIRE(comfortableHeight == doctest::Approx(32.0f));

    context.SetTheme(Theme::Light());
    REQUIRE(context.GetTheme().Colors.Background == Theme::Light().Colors.Background);
    REQUIRE(context.NeedsLayout());

    context.SetTheme(Theme::Dark(Density::Compact));
    context.LayoutIfNeeded({400.0f, 200.0f});
    REQUIRE_FALSE(context.NeedsLayout());
    REQUIRE(button.Bounds().H < comfortableHeight);

    context.SetTheme(Theme::Dark(Density::Spacious));
    context.LayoutIfNeeded({400.0f, 200.0f});
    REQUIRE(button.Bounds().H == doctest::Approx(38.0f));
    REQUIRE(button.Bounds().H > comfortableHeight);

    context.SetTheme(Theme::Minimal());
    REQUIRE(context.GetTheme().Radius.Medium == doctest::Approx(3.0f));
    REQUIRE(context.NeedsLayout());
}

TEST_CASE("Render after SetTheme still draws through NullDevice") {
    UiContext context;
    context.SetAutoSizeSettings(ui::AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    root->Add<Button>("Push");
    root->Add<Label>("hello");
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({400.0f, 200.0f});

    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 400, 200);
    context.Render(device, swapchain, 0.0, {400.0f, 200.0f}, 1.0f);
    const long before = device.TriangleCount;
    REQUIRE(before > 0);

    context.SetTheme(Theme::Light());
    context.Render(device, swapchain, 0.0, {400.0f, 200.0f}, 1.0f);
    REQUIRE(device.TriangleCount > before);
}
