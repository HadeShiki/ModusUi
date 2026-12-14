# ModusUi

A desktop GUI framework in pure C++20. Retained mode: you build the widget
tree once in code, the framework keeps it, and only repaints / relayouts the
parts that actually changed.

Stack: GLFW (window, input), Vulkan on Windows/Linux and Metal on macOS
behind our own RHI, Yoga for Flexbox layout, FreeType for text,
stb_image for images. Everything we write is `.hpp` / `.cpp` — no scripts,
no markup files, no other language in the loop.

## Build

Windows (Visual Studio 2022/2026, Vulkan SDK installed):

    cmake --preset x64-debug
    cmake --build --preset x64-debug

Linux / macOS: same idea with the `linux-debug` / `macos-debug` presets.
Executable lands in `out/build/<preset>/ModusUi/Examples/Gallery`

Options: `MODUSUI_BACKEND=vulkan|metal` (default: auto per OS),
`MODUSUI_BUILD_EXAMPLES`, `MODUSUI_BUILD_TESTS`

## Status

Working: memory allocators, GLFW platform layer, Vulkan renderer,
FreeType text with atlas + caching, Yoga layout with dirty flags,
Tier 1 + Tier 2 controls, virtualized list, examples, tests.

Not yet: Metal backend (macOS), DirectX12 (stub folder), native file
dialogs, screen reader backends, NanoVG bridge (Compositor draws
primitives itself for now — see `docs/ARCHITECTURE.md`)

Notes live in `docs/` History is local commits only; nothing is pushed
automatically.
