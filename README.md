# ModusUi

A small desktop GUI thing in C++. You build the widget tree in code, it
sticks around in memory, and only the bits that changed actually get
relaid out or repainted. No markup, no scripts — just `.hpp` / `.cpp`.

Inside: GLFW for windows and input, Vulkan on Windows/Linux, Metal on
macOS (both behind our own little RHI), Yoga doing Flexbox layout,
FreeType + HarfBuzz for text (shaping, font fallbacks, bidi), stb_image
for pictures.

## Build

You need CMake, Ninja and the Vulkan SDK. On Windows:

    cmake --preset x64-debug
    cmake --build --preset x64-debug

Linux and macOS are the same deal with the `linux-debug` / `macos-debug`
presets. Stuff ends up in `out/build/<preset>/`.

Tests are doctest-based:

    ctest --test-dir out/build/x64-debug

## Where it stands

The Vulkan path runs. Controls, text, layout, examples — enough to poke
at. The Gallery example is a Settings-style app with switchable
Dark/Light/Minimal themes and densities. Metal is still a stub, file
dialogs and screen readers aren't there yet. More in
`docs/ARCHITECTURE.md` and `docs/DESIGN_SYSTEM.md`.
