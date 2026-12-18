# Starline-Remake

An unofficial remake of the Starline menu in Dear ImGui, running as a standalone Win32 + DirectX 11 application.

![aimbot page](docs/aimbot.png)

| Color picker | Players page |
|---|---|
| ![color picker](docs/color_picker.png) | ![players page](docs/players.png) |

This is an interface only. The controls keep their own state in memory and are not connected to any game.

## Features

- Custom checkbox, slider, dropdown, multi-select, color picker, tabs, groups and nested rows
- Color picker with alpha, rainbow and pulse modes, presets, and RGBA or hex input
- Transparent rounded window through DirectComposition
- Per-monitor DPI support, with text rasterized at its exact pixel size
- Frame-rate independent animations

## Status

The aimbot and players pages are filled in. The remaining pages, the search and save buttons and the custom shader panel are not implemented. Settings are not saved to disk.

## Building

Requires Windows 10 or later, Visual Studio with the C++ desktop workload, and CMake 3.21 or later.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\Starline-Remake.exe
```

Clone into a short path. Visual Studio fails when the full path goes over 260 characters.
The `fonts` folder must stay next to the executable.

## Structure

| Folder | Contents |
|---|---|
| `src/app` | Window, renderer and main loop |
| `src/ui` | Drawing, text, animation, widgets and popups |
| `src/pages` | Page layouts |
| `src/settings` | Default values |
| `external` | Third-party code and fonts |

Colors and sizes are in `src/ui/theme.hpp`.

## Credits

- Original interface design: [Starline](https://starline.one/). This project is an unofficial remake and is not affiliated with or endorsed by Starline.
- Visual reference: [video by h3z1](https://www.youtube.com/watch?v=HONXNZ1a84Y)
- Third-party components: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

## License

The code is released under the [MIT License](LICENSE). You may use and modify it, but the copyright notice and license text must stay in every copy.

The license does not cover the Starline name or design, or the profile photo in `src/resources/avatar_data.hpp`. Replace the photo if you reuse the project.
