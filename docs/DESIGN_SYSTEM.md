# Design system

How controls get their look. Short version: controls never pick colors,
sizes or fonts themselves. They ask the resolver, which mixes theme
tokens, the widget's visual state, and any per-widget `Style` overrides
into one `ResolvedStyle`, then paint geometry from that.

## Three layers

- **Core** (`Core/`, `UI/Widget`, `UI/Layout`, `Rendering/`): tree,
  layout, input, focus, text measurement, compositing. No visual
  opinions beyond "here is the resolved style, draw it".
- **Design system** (`Themes/`): tokens, themes, typography, and the
  resolver. This is the only place that knows what "primary button"
  looks like.
- **Components** (`Controls/`): behavior, value, events, accessibility.
  Painting is geometry and text placement over a `ResolvedStyle`.

## Tokens

All under `ModusUi/Themes/Tokens/`, grouped into one `Theme` struct:

| Group | Holds |
| --- | --- |
| `Colors` | semantic roles (`Primary`, `Surface`, `TextPrimary`, ...), `On*` foregrounds, disabled colors, state overlays with alpha |
| `Typography` | roles (`Display` ... `Overline`), each a `TextStyle` (family, weight, size, line height, letter spacing) |
| `Spacing` | `None` to `XXLarge` scale |
| `Radius`, `Borders` | corner radii (`Full` is a large sentinel, clamped to half the smaller side when painting), border widths |
| `Elevation` | `ShadowStyle` per level |
| `Motion` | durations and easings |
| `Components` | per-control metrics: heights and padding per `ComponentSize`, check/radio/slider/scrollbar/progress/combo numbers |

Factories: `Theme::Dark()`, `Theme::Light()`, `Theme::Minimal()`, each
taking a `Density` (`Compact` / `Comfortable` / `Spacious`, default
Comfortable). Density is baked into the tokens at construction: spacing
scales, control heights shift, paddings scale. Minimal is a dark,
monochrome, near-square variant with one desaturated accent.

## Resolution and overrides

`ComponentResolver` turns `(theme, variant/size, VisualStateSet, Style)`
into a `ResolvedStyle`. Precedence, per property:

1. Token base for the variant and size.
2. Explicit `Style` overrides replace the base for their property
   (`Background`, `TextColor`, `BorderColor`, `CornerRadius`,
   `FontSize`). `FontSize` replaces size only; the role's weight,
   line height and letter spacing stay.
3. State overlays composite over the base, in fixed order
   Selected, Hovered, Pressed — including over an explicit
   `Background` override. So an overridden button still lightens on
   hover; the override is the base color, not a freeze.
4. Disabled skips overlays entirely: background is the override if set,
   else `DisabledContainer`; foreground is `TextColor` if set, else
   `DisabledContent`.
5. The focus ring is separate: drawn exactly when focused and not
   disabled, whatever the background override or state.
6. `Opacity` multiplies the final alphas.

`VisualStateSet::FromWidget` reads hover/press/focus/enabled off a
widget; `Selected` is set by controls that have a selection concept.

## Typography

Controls resolve a `TextStyle` by role (`ResolveTextStyleFor`), with
`Style.FontSize` as a size-only override. The font for a style is found
by registry key `family#Weight` (`sans#Medium`, ...), falling back to
the plain family key, then the default font. Measure and paint use the
same resolution through `MakeLayoutParamsEnv` / `Painter::LayoutText`,
and letter spacing participates in both measurement and the text cache
key.

## Switching themes at runtime

```cpp
context.SetTheme(Theme::Light(context.GetTheme().DensityProfile));
```

`SetTheme` swaps the theme, marks the whole tree dirty (paint + layout,
including Yoga measure nodes), and requests a repaint. It does not
clear the text cache: glyphs and layouts are theme-independent, only
their colors and metrics change. Prefer `SetTheme` over assigning
through `MutableTheme()`, which skips invalidation.

## Rules for control code

- No `theme.<Field>` access and no `Darken`/`WithAlpha` math in
  controls. Pass the whole theme to a `Resolve*` call.
- Audit before committing migration work:

      grep "Theme()\.[A-Z]" Controls/
      grep "theme\.[A-Z]" Controls/
      grep "Darken|WithAlpha" Controls/

  All three should come back empty.
- New visual values go in tokens, new combinations go in the resolver,
  new behavior goes in the control.

## Adding a theme

Write a factory like `Theme::Minimal`: start from a default `Theme`,
override the token groups that differ, finish with `ApplyDensity`.
Nothing else needs to change — every control resolves from tokens.
