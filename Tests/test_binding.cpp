#include <ModusUi/Controls/CheckBox.hpp>
#include <ModusUi/Controls/Slider.hpp>
#include <ModusUi/Core/Object/ObservableValue.hpp>
#include <ModusUi/UI/Binding/Binding.hpp>

#include <doctest/doctest.h>

using namespace modusui;

TEST_CASE("ObservableValue notifies on change only") {
    ObservableValue<int> source{1};
    int notifications = 0;
    source.Subscribe([&notifications](const int&) { ++notifications; });
    source.Set(1);
    REQUIRE(notifications == 0);
    source.Set(2);
    REQUIRE(notifications == 1);
    REQUIRE(source.Get() == 2);
}

TEST_CASE("CheckBox two-way binding stays in sync") {
    ObservableValue<bool> source{false};
    CheckBox checkBox{"Agree"};
    checkBox.BindChecked(source);
    REQUIRE_FALSE(checkBox.IsChecked());
    source.Set(true);
    REQUIRE(checkBox.IsChecked());
    checkBox.SetChecked(false);
    REQUIRE_FALSE(source.Get());
}

TEST_CASE("Generic two-way binding round-trips through getter and setter") {
    ObservableValue<int> source{1};
    int widgetValue = 0;
    std::function<void()> widgetChanged;
    auto handle = ui::BindTwoWay<int>(
        source, [&widgetValue]() { return widgetValue; },
        [&widgetValue](const int& value) { widgetValue = value; },
        [&widgetChanged](std::function<void()> callback) { widgetChanged = std::move(callback); });
    REQUIRE(widgetValue == 1);
    source.Set(5);
    REQUIRE(widgetValue == 5);
    widgetValue = 9;
    widgetChanged();
    REQUIRE(source.Get() == 9);
    handle.Release();
    source.Set(12);
    REQUIRE(widgetValue == 9);
}

TEST_CASE("Slider two-way binding stays in sync") {
    ObservableValue<double> source{0.25};
    Slider slider;
    slider.BindValue(source);
    REQUIRE(slider.Value() == doctest::Approx(0.25));
    source.Set(0.75);
    REQUIRE(slider.Value() == doctest::Approx(0.75));
    slider.SetValue(0.5);
    REQUIRE(source.Get() == doctest::Approx(0.5));
}
