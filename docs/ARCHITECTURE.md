# Architecture notes

Short version of how the pieces fit. Read this before touching code.

## Layers

    Examples / user app
        |
    Controls (Button, TextBox, ...)        Themes (tokens + resolver)
        |                                      |
        +---------- UI core: Widget tree, Style, events, focus, binding
        |
    Layout (Yoga)      Text (FreeType + HarfBuzz)      Compositor (batches draws)
        |                    |                     |
        +---- Core: Memory, Object, Event, Reflection
        |
    RHI (Device / Swapchain / Texture / Buffer)
        |
    Vulkan (Win/Linux)   Metal (macOS, later)   GLFW platform under everything

Public headers expose only ModusUi C++ types. GLFW, FreeType, Yoga and
Vulkan types stay in `.cpp` files and in `Platform/` / backend folders.

## Design system

Controls do not choose their own colors or metrics. `Themes/` holds
grouped tokens (colors, typography, spacing, radius, elevation, motion,
per-component metrics) and `ComponentResolver`, which folds tokens,
visual state and per-widget `Style` overrides into a `ResolvedStyle`
that `Controls/` paints from. Themes are values:
`UiContext::SetTheme` swaps one at runtime and invalidates the tree.
See `DESIGN_SYSTEM.md`.

## Retained mode, dirty flags

The tree is built by user code once. Every `Object` (widgets included)
carries dirty flags: Style, Layout, Paint, Text, Children, Visibility.
Changes mark the object, and ancestors only where needed (a paint-only
change never relayouts). The frame loop runs Yoga only when something
is layout-dirty, repaints only dirty subtrees, and waits on the OS when
nothing is dirty and nothing is animating.

## Memory

Five allocators in `Core/Memory` (see `Memory/README` notes in code):
frame (scratch, reset each frame), arena (per-window tree/layout data),
pool (fixed-size widget/event objects), resource (ref-counted textures,
fonts, text-layout cache), and the GPU manager, which retires GPU
handles only after submitted frames are done with them. Yoga, FreeType
and HarfBuzz keep their own internal allocations; ours cover what we own.

## Text

FreeType rasterizes glyphs into atlas pages. HarfBuzz shapes runs
(kerning, ligatures, combining marks) against per-face font functions
backed by FreeType, HarfBuzz does not bring a second FreeType copy.
Codepoints the requested face lacks fall back through a chain of system
fonts loaded at startup (distinct Regular/Medium/Bold faces when the
platform provides them). Layout results (lines, positions, metrics) are
cached by (face, size, text, width, alignment, letter spacing) and
reused by both painting and Yoga measure callbacks.

Mixed-direction text follows UAX #9: `Rendering/Text/Bidi` computes
embedding levels (bidi-class and mirror tables generated from the UCD,
oracle-checked against FriBidi), codepoints are shaped in runs split by
face and level parity, and lines are reordered to visual order (L2)
with bracket mirroring at odd levels. Bracket-pair processing (N0) is
the one piece skipped. UTF-8 decoding is hardened: overlong forms,
surrogates and out-of-range sequences decode to U+FFFD.

## Rendering now, NanoVG later

The Compositor tessellates rounded rects, circles, gradients and images
itself and batches them into a few RHI draws per frame. NanoVG was
planned as the geometry generator plugged into the Compositor, but its
render-interface bridge needs a spike against the Vulkan backend first;
until that passes, NanoVG is not a dependency. The Painter API is shaped
like NanoVG's (path, fill, gradient, scissor) so the bridge drops in
without touching control code.

## Platform

One `Platform/Common` interface set, GLFW underneath on all three OSes
for now. No hand-written Win32/Cocoa/X11 beyond the Metal surface on
macOS later. Multiple windows are supported by design: no singletons,
each window owns its tree, context and swapchain.
