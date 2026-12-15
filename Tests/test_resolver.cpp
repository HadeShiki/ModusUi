#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Rendering/Text/TextSystem.hpp>
#include <ModusUi/Themes/ComponentResolver.hpp>

#include <doctest/doctest.h>

#include <cmath>

using namespace modusui;

namespace {

bool ApproxColor(const Color& a, const Color& b) {
    const auto close = [](float x, float y) { return std::abs(x - y) < 0.0001f; };
    return close(a.R, b.R) && close(a.G, b.G) && close(a.B, b.B) && close(a.A, b.A);
}

const Color kRed{1.0f, 0.0f, 0.0f, 1.0f};
const Color kGreen{0.0f, 1.0f, 0.0f, 1.0f};

} // namespace

TEST_CASE("Override background is the base and hover overlays it") {
    const Theme theme = Theme::Dark();
    Style style;
    style.Background = kRed;
    VisualStateSet states;
    states.Hovered = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        style);
    REQUIRE(ApproxColor(resolved.Background,
                        CompositeOver(kRed, theme.Colors.HoverOverlay)));
    REQUIRE(resolved.Background.G == doctest::Approx(0.08f));
}

TEST_CASE("Override background survives disabled flat with disabled foreground") {
    const Theme theme = Theme::Dark();
    Style style;
    style.Background = kRed;
    VisualStateSet states;
    states.Disabled = true;
    states.Hovered = true;
    states.Pressed = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        style);
    REQUIRE(resolved.Background == kRed);
    REQUIRE(resolved.Foreground == theme.Colors.DisabledContent);
    REQUIRE_FALSE(resolved.DrawFocusRing);
}

TEST_CASE("TextColor override wins over disabled content") {
    const Theme theme = Theme::Dark();
    Style style;
    style.TextColor = kGreen;
    VisualStateSet states;
    states.Disabled = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        style);
    REQUIRE(resolved.Foreground == kGreen);
    REQUIRE(resolved.Background == theme.Colors.DisabledContainer);
}

TEST_CASE("Override background keeps focus ring without state overlay") {
    const Theme theme = Theme::Dark();
    Style style;
    style.Background = kRed;
    VisualStateSet states;
    states.Focused = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        style);
    REQUIRE(resolved.Background == kRed);
    REQUIRE(resolved.DrawFocusRing);
    REQUIRE(resolved.FocusRingColor == theme.Colors.Focus);
    REQUIRE(resolved.FocusRingWidth == doctest::Approx(theme.Borders.FocusWidth));
}

TEST_CASE("Primary button resolves token base, padding, height, and type role") {
    const Theme theme = Theme::Dark();
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium,
                                        VisualStateSet{}, Style{});
    REQUIRE(resolved.Background == theme.Colors.Primary);
    REQUIRE(resolved.Foreground == theme.Colors.OnPrimary);
    REQUIRE(resolved.Padding.Left == doctest::Approx(14.0f));
    REQUIRE(resolved.MinHeight == doctest::Approx(32.0f));
    REQUIRE(resolved.Text == theme.Typography.Button);
    REQUIRE_FALSE(resolved.DrawFocusRing);
}

TEST_CASE("All button variants resolve distinct bases") {
    const Theme theme = Theme::Dark();
    const auto ghost = ResolveButton(theme, ButtonVariant::Ghost, ComponentSize::Medium,
                                     VisualStateSet{}, Style{});
    REQUIRE(ghost.Background == Color::Transparent());
    REQUIRE(ghost.Foreground == theme.Colors.TextPrimary);

    VisualStateSet hovered;
    hovered.Hovered = true;
    const auto ghostHover = ResolveButton(theme, ButtonVariant::Ghost, ComponentSize::Medium, hovered,
                                          Style{});
    REQUIRE(ghostHover.Background.A == doctest::Approx(theme.Colors.HoverOverlay.A));

    const auto outline = ResolveButton(theme, ButtonVariant::Outline, ComponentSize::Medium,
                                       VisualStateSet{}, Style{});
    REQUIRE(outline.Foreground == theme.Colors.Primary);
    REQUIRE(outline.BorderColor == theme.Colors.Primary);
    REQUIRE(outline.BorderWidth == doctest::Approx(theme.Borders.Width));

    const auto danger = ResolveButton(theme, ButtonVariant::Danger, ComponentSize::Medium,
                                      VisualStateSet{}, Style{});
    REQUIRE(danger.Background == theme.Colors.Danger);
    REQUIRE(danger.Foreground == theme.Colors.OnDanger);
}

TEST_CASE("Component sizes drive resolved heights") {
    const Theme theme = Theme::Dark();
    REQUIRE(ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Small, VisualStateSet{},
                          Style{})
                .MinHeight == doctest::Approx(26.0f));
    REQUIRE(ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Large, VisualStateSet{},
                          Style{})
                .MinHeight == doctest::Approx(38.0f));
    REQUIRE(ResolveTextField(theme, ComponentSize::Small, VisualStateSet{}, Style{}).MinHeight ==
            doctest::Approx(26.0f));
    REQUIRE(ResolveTextField(theme, ComponentSize::Large, VisualStateSet{}, Style{}).MinHeight ==
            doctest::Approx(38.0f));
}

TEST_CASE("Selected hovered pressed overlays stack in fixed order") {
    const Theme theme = Theme::Dark();
    VisualStateSet states;
    states.Selected = true;
    states.Hovered = true;
    states.Pressed = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        Style{});
    Color expected = CompositeOver(theme.Colors.Primary, theme.Colors.SelectedOverlay);
    expected = CompositeOver(expected, theme.Colors.HoverOverlay);
    expected = CompositeOver(expected, theme.Colors.PressedOverlay);
    REQUIRE(ApproxColor(resolved.Background, expected));
}

TEST_CASE("Disabled suppresses every overlay and the focus ring") {
    const Theme theme = Theme::Dark();
    VisualStateSet states;
    states.Disabled = true;
    states.Selected = true;
    states.Hovered = true;
    states.Pressed = true;
    states.Focused = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium, states,
                                        Style{});
    REQUIRE(resolved.Background == theme.Colors.DisabledContainer);
    REQUIRE(resolved.Foreground == theme.Colors.DisabledContent);
    REQUIRE_FALSE(resolved.DrawFocusRing);
}

TEST_CASE("Radius FontSize opacity and border overrides apply per property") {
    const Theme theme = Theme::Dark();
    Style style;
    style.CornerRadius = 12.0f;
    style.FontSize = 20.0f;
    style.BorderColor = kGreen;
    style.Opacity = 0.5f;
    VisualStateSet hovered;
    hovered.Hovered = true;
    const auto resolved = ResolveButton(theme, ButtonVariant::Secondary, ComponentSize::Medium,
                                        hovered, style);
    REQUIRE(resolved.CornerRadius == doctest::Approx(12.0f));
    REQUIRE(resolved.Text.Size == doctest::Approx(20.0f));
    REQUIRE(resolved.Text.Weight == theme.Typography.Button.Weight);
    REQUIRE(resolved.Text.LineHeight == doctest::Approx(theme.Typography.Button.LineHeight));
    REQUIRE(ApproxColor(resolved.BorderColor, Color{0.0f, 1.0f, 0.0f, 0.5f}));
    REQUIRE(resolved.Background.A == doctest::Approx(0.5f));
    REQUIRE(resolved.Foreground.A == doctest::Approx(0.5f));
}

TEST_CASE("TextField resolves surface border selection and muted text") {
    const Theme theme = Theme::Dark();
    const auto resolved =
        ResolveTextField(theme, ComponentSize::Medium, VisualStateSet{}, Style{});
    REQUIRE(resolved.Background == theme.Colors.Surface);
    REQUIRE(resolved.Foreground == theme.Colors.TextPrimary);
    REQUIRE(resolved.BorderColor == theme.Colors.Border);
    REQUIRE(resolved.CornerRadius == doctest::Approx(theme.Radius.Small));
    REQUIRE(resolved.Text == theme.Typography.Body);
    REQUIRE(resolved.SelectionBackground.A == doctest::Approx(0.35f));
    REQUIRE(resolved.SelectionBackground.R == doctest::Approx(theme.Colors.Primary.R));
    REQUIRE(resolved.MutedForeground == theme.Colors.TextSecondary);

    VisualStateSet focused;
    focused.Focused = true;
    const auto focusedResolved = ResolveTextField(theme, ComponentSize::Medium, focused, Style{});
    REQUIRE(focusedResolved.DrawFocusRing);
    REQUIRE(focusedResolved.BorderColor == theme.Colors.Border);

    VisualStateSet disabled;
    disabled.Disabled = true;
    const auto disabledResolved = ResolveTextField(theme, ComponentSize::Medium, disabled, Style{});
    REQUIRE(disabledResolved.MutedForeground == theme.Colors.DisabledContent);
}

TEST_CASE("CheckBox and Radio resolve checked accents") {
    const Theme theme = Theme::Dark();
    const auto checkedBox =
        ResolveCheckBox(theme, VisualStateSet{}, true, Style{});
    REQUIRE(checkedBox.Fill == theme.Colors.Primary);
    REQUIRE(checkedBox.Accent == theme.Colors.OnPrimary);
    REQUIRE(checkedBox.BorderColor == theme.Colors.Primary);
    REQUIRE(checkedBox.BoxSize == doctest::Approx(18.0f));

    const auto uncheckedBox =
        ResolveCheckBox(theme, VisualStateSet{}, false, Style{});
    REQUIRE(uncheckedBox.Fill == theme.Colors.Surface);
    REQUIRE(uncheckedBox.Accent == Color::Transparent());

    VisualStateSet disabled;
    disabled.Disabled = true;
    const auto disabledBox = ResolveCheckBox(theme, disabled, true, Style{});
    REQUIRE(disabledBox.Accent == theme.Colors.DisabledContent);

    const auto checkedRadio = ResolveRadio(theme, VisualStateSet{}, true, Style{});
    REQUIRE(checkedRadio.Accent == theme.Colors.Primary);
    REQUIRE(checkedRadio.InnerRatio == doctest::Approx(0.28f));
    const auto uncheckedRadio = ResolveRadio(theme, VisualStateSet{}, false, Style{});
    REQUIRE(uncheckedRadio.Accent == Color::Transparent());
}

TEST_CASE("Slider ScrollBar ProgressBar Separator Panel resolve token colors") {
    const Theme theme = Theme::Dark();
    const auto slider = ResolveSlider(theme, VisualStateSet{}, false, Style{});
    REQUIRE(slider.Background == theme.Colors.SurfaceVariant);
    REQUIRE(slider.Fill == theme.Colors.Primary);
    REQUIRE(slider.TrackHeight == doctest::Approx(4.0f));
    REQUIRE(slider.ThumbRadius == doctest::Approx(7.0f));

    VisualStateSet disabled;
    disabled.Disabled = true;
    REQUIRE(ResolveSlider(theme, disabled, false, Style{}).Fill == theme.Colors.DisabledContent);

    const auto bar = ResolveScrollBar(theme, VisualStateSet{}, false, Style{});
    REQUIRE(bar.Background.A == doctest::Approx(0.25f));
    REQUIRE(bar.Foreground.A == doctest::Approx(0.7f));
    const auto barDragging = ResolveScrollBar(theme, VisualStateSet{}, true, Style{});
    REQUIRE(barDragging.Foreground == theme.Colors.Primary);

    const auto progress = ResolveProgressBar(theme, VisualStateSet{}, Style{});
    REQUIRE(progress.Fill == theme.Colors.Primary);
    REQUIRE(progress.FillAlt == LerpColor(theme.Colors.Primary, Color::Black(), 0.25f));
    REQUIRE_FALSE(progress.FillAlt == progress.Fill);

    const auto separator = ResolveSeparator(theme, VisualStateSet{}, Style{});
    REQUIRE(separator.Background == theme.Colors.Border);
    REQUIRE(separator.BorderWidth == doctest::Approx(theme.Borders.Width));

    REQUIRE(ResolvePanel(theme, SurfaceKind::Surface, VisualStateSet{}, Style{}).Background ==
            theme.Colors.Surface);
    REQUIRE(ResolvePanel(theme, SurfaceKind::SurfaceVariant, VisualStateSet{}, Style{}).Background ==
            theme.Colors.SurfaceVariant);
    REQUIRE(ResolvePanel(theme, SurfaceKind::Background, VisualStateSet{}, Style{}).Background ==
            theme.Colors.Background);
    REQUIRE(ResolvePanel(theme, SurfaceKind::SurfaceElevated, VisualStateSet{}, Style{}).Background ==
            theme.Colors.SurfaceElevated);
}

TEST_CASE("Non-interactive surfaces ignore hover and press overlays") {
    const Theme theme = Theme::Dark();
    VisualStateSet hovered;
    hovered.Hovered = true;
    VisualStateSet pressed;
    pressed.Pressed = true;
    VisualStateSet disabled;
    disabled.Disabled = true;

    REQUIRE(ResolvePanel(theme, SurfaceKind::Background, hovered, Style{}).Background ==
            theme.Colors.Background);
    REQUIRE(ResolvePanel(theme, SurfaceKind::Surface, pressed, Style{}).Background ==
            theme.Colors.Surface);
    REQUIRE(ResolvePanel(theme, SurfaceKind::Surface, disabled, Style{}).Background ==
            theme.Colors.DisabledContainer);
    REQUIRE(ResolveLabel(theme, TypographyRole::Body, hovered, Style{}).Background ==
            Color::Transparent());
    REQUIRE(ResolveSeparator(theme, hovered, Style{}).Background == theme.Colors.Border);
    REQUIRE(ResolvePopup(theme, pressed, Style{}).Background == theme.Colors.SurfaceElevated);
    REQUIRE(ResolveProgressBar(theme, hovered, Style{}).Background ==
            ResolveProgressBar(theme, VisualStateSet{}, Style{}).Background);

    const auto buttonHovered = ResolveButton(theme, ButtonVariant::Primary, ComponentSize::Medium,
                                             hovered, Style{});
    REQUIRE_FALSE(buttonHovered.Background == theme.Colors.Primary);
}

TEST_CASE("Label resolves its typography role with size-only override") {
    const Theme theme = Theme::Dark();
    const auto heading = ResolveLabel(theme, TypographyRole::Heading, VisualStateSet{}, Style{});
    REQUIRE(heading.Text == theme.Typography.Heading);
    Style style;
    style.FontSize = 9.0f;
    const auto overridden = ResolveLabel(theme, TypographyRole::Heading, VisualStateSet{}, style);
    REQUIRE(overridden.Text.Size == doctest::Approx(9.0f));
    REQUIRE(overridden.Text.Weight == theme.Typography.Heading.Weight);
    REQUIRE(overridden.Text.LineHeight == doctest::Approx(theme.Typography.Heading.LineHeight));
}

TEST_CASE("CompositeOver handles transparent and opaque extremes") {
    REQUIRE(CompositeOver(Color::Transparent(), Color::Transparent()) == Color::Transparent());
    REQUIRE(CompositeOver(kRed, Color::White()) == Color::White());
    const Color half = CompositeOver(Color::Transparent(), Color{1.0f, 1.0f, 1.0f, 0.5f});
    REQUIRE(half.A == doctest::Approx(0.5f));
    REQUIRE(half.R == doctest::Approx(1.0f));
}

TEST_CASE("VisualStatesOf reads widget interaction flags") {
    Button button("x");
    button.SetHovered(true);
    button.SetPressed(true);
    button.SetEnabled(false);
    const VisualStateSet states = VisualStatesOf(button);
    REQUIRE(states.Hovered);
    REQUIRE(states.Pressed);
    REQUIRE(states.Disabled);
    REQUIRE_FALSE(states.Focused);
    REQUIRE_FALSE(states.Selected);
}

TEST_CASE("Font registry keys fall back to family then default") {
    REQUIRE(FontRegistryKey("sans", FontWeight::Bold) == "sans#Bold");
    REQUIRE(FontRegistryKey("sans", FontWeight::Regular) == "sans#Regular");
    rendering::text::TextSystem textSystem;
    const auto font = textSystem.LoadDefaultFont();
    if (!font.Valid()) {
        WARN("No default font available; skipping registry checks");
        return;
    }
    textSystem.RegisterFont("custom#Bold", font);
    REQUIRE(textSystem.FindFont("custom#Bold") == font);
    REQUIRE(textSystem.FindFont("custom#Regular") == textSystem.DefaultFont());
    REQUIRE(textSystem.FindFont("unknown") == textSystem.DefaultFont());
    ResolveFont(textSystem, TextStyle{"sans", FontWeight::Medium, 14.0f, 1.25f, 0.0f});
}

TEST_CASE("Letter spacing widens measured text") {
    rendering::text::TextSystem textSystem;
    const auto font = textSystem.LoadDefaultFont();
    if (!font.Valid()) {
        WARN("No default font available; skipping letter spacing check");
        return;
    }
    rendering::text::LayoutParams normal;
    normal.Font = font;
    normal.Size = 14.0f;
    normal.Wrap = false;
    rendering::text::LayoutParams spaced = normal;
    spaced.LetterSpacing = 2.0f;
    const auto plainLayout = textSystem.Layout("Wide", normal);
    const auto spacedLayout = textSystem.Layout("Wide", spaced);
    REQUIRE(spacedLayout->Width > plainLayout->Width);
    const auto cachedAgain = textSystem.Layout("Wide", spaced);
    REQUIRE(cachedAgain.get() == spacedLayout.get());
}
