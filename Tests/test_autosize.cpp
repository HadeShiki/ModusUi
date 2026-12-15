#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <doctest/doctest.h>

#include <memory>

using namespace modusui;
using namespace modusui::ui;

TEST_CASE("ComputeAutoSize scales to fit the reference size") {
    const AutoSizeSettings settings;
    REQUIRE(ComputeAutoSize({2560.0f, 1440.0f}, settings).Scale == doctest::Approx(2.0f));
    REQUIRE(ComputeAutoSize({1280.0f, 720.0f}, settings).Scale == doctest::Approx(1.0f));
    REQUIRE(ComputeAutoSize({640.0f, 360.0f}, settings).Scale == doctest::Approx(0.5f));
    REQUIRE(ComputeAutoSize({390.0f, 844.0f}, settings).Scale == doctest::Approx(0.5f));
    REQUIRE(ComputeAutoSize({5120.0f, 2880.0f}, settings).Scale == doctest::Approx(2.5f));
    REQUIRE(ComputeAutoSize({0.0f, 0.0f}, settings).Scale == doctest::Approx(1.0f));
    const AutoSizeSettings disabled{.Enabled = false};
    REQUIRE(ComputeAutoSize({2560.0f, 1440.0f}, disabled).Scale == doctest::Approx(1.0f));
}

TEST_CASE("ComputeAutoSize classifies by logical width") {
    const AutoSizeSettings settings;
    REQUIRE(ComputeAutoSize({719.0f, 800.0f}, settings).Class == SizeClass::Compact);
    REQUIRE(ComputeAutoSize({720.0f, 800.0f}, settings).Class == SizeClass::Regular);
    REQUIRE(ComputeAutoSize({1199.0f, 800.0f}, settings).Class == SizeClass::Regular);
    REQUIRE(ComputeAutoSize({1200.0f, 800.0f}, settings).Class == SizeClass::Wide);
    REQUIRE(DensityForSizeClass(SizeClass::Compact) == Density::Compact);
    REQUIRE(DensityForSizeClass(SizeClass::Regular) == Density::Comfortable);
    REQUIRE(DensityForSizeClass(SizeClass::Wide) == Density::Spacious);
}

TEST_CASE("AutoSize lays out in reference space and maps pointer input") {
    UiContext context;
    auto root = std::make_unique<Panel>();
    root->MutableStyle().Padding = {150.0f, 0.0f, 0.0f, 0.0f};
    bool clicked = false;
    auto& button = root->Add<Button>("Auto");
    button.OnClick([&clicked]() { clicked = true; });
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({200.0f, 200.0f});

    REQUIRE(context.AutoScale() == doctest::Approx(0.5f));
    REQUIRE(context.LayoutSize().W == doctest::Approx(400.0f));
    REQUIRE(context.LayoutSize().H == doctest::Approx(400.0f));
    REQUIRE(button.Bounds().X >= doctest::Approx(150.0f));

    context.HandleEvent(MouseButtonEvent{{25.0f, 10.0f}, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{{25.0f, 10.0f}, 0, false, 0});
    REQUIRE_FALSE(clicked);

    context.HandleEvent(MouseButtonEvent{{100.0f, 10.0f}, 0, true, 0});
    context.HandleEvent(MouseButtonEvent{{100.0f, 10.0f}, 0, false, 0});
    REQUIRE(clicked);
}

TEST_CASE("AutoSize disabled keeps layout and input in window space") {
    UiContext context;
    context.SetAutoSizeSettings(AutoSizeSettings{.Enabled = false});
    auto root = std::make_unique<Panel>();
    context.SetRoot(std::move(root));
    context.LayoutIfNeeded({200.0f, 200.0f});

    REQUIRE(context.AutoScale() == doctest::Approx(1.0f));
    REQUIRE(context.LayoutSize().W == doctest::Approx(200.0f));
}

TEST_CASE("Auto density follows size class until the user sets a theme") {
    UiContext context;
    auto root = std::make_unique<Panel>();
    context.SetRoot(std::move(root));

    context.LayoutIfNeeded({600.0f, 800.0f});
    REQUIRE(context.SizeClass() == SizeClass::Compact);
    REQUIRE(context.GetTheme().DensityProfile == Density::Compact);

    context.LayoutIfNeeded({1600.0f, 900.0f});
    REQUIRE(context.SizeClass() == SizeClass::Wide);
    REQUIRE(context.GetTheme().DensityProfile == Density::Spacious);

    context.SetTheme(Theme::Dark(Density::Compact));
    context.LayoutIfNeeded({1600.0f, 900.0f});
    REQUIRE(context.GetTheme().DensityProfile == Density::Compact);
}

TEST_CASE("Size class change callback fires on breakpoint cross") {
    UiContext context;
    auto root = std::make_unique<Panel>();
    context.SetRoot(std::move(root));
    int changes = 0;
    SizeClass lastClass = SizeClass::Regular;
    context.OnSizeClassChanged = [&changes, &lastClass](SizeClass sizeClass) {
        ++changes;
        lastClass = sizeClass;
    };

    context.LayoutIfNeeded({1000.0f, 700.0f});
    REQUIRE(changes == 1);
    REQUIRE(lastClass == SizeClass::Regular);
    context.LayoutIfNeeded({600.0f, 700.0f});
    REQUIRE(changes == 2);
    REQUIRE(lastClass == SizeClass::Compact);
    context.LayoutIfNeeded({650.0f, 700.0f});
    REQUIRE(changes == 2);
    context.LayoutIfNeeded({1400.0f, 700.0f});
    REQUIRE(changes == 3);
    REQUIRE(lastClass == SizeClass::Wide);
}
