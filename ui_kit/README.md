# UI Kit

Standalone Dear ImGui (v1.92.3) + DirectX 11 app: dark (emerald) and light themes with animated switching,
floating capsule navigation, glass cards on a dot-grid background, animated widgets. F3 toggles the debug overlay.
Visual style derived from Vesta (Apache-2.0); contains no game-related code.

Build (Visual Studio 2022, x64):

    cmake -S ui_kit -B ui_kit/build -G "Visual Studio 17 2022" -A x64
    cmake --build ui_kit/build --config Release

Files: `src/main.cpp` (Win32 window + D3D11), `src/theme.*` (palette, fonts, animation helpers),
`src/widgets.*` (toggle, slider, select, color, card, tabs), `src/app.cpp` (pages).
