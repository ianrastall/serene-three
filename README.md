# Serene Three

<img src="app/resources/serene-three.png" width="96" alt="Serene Three ceramic tile icon">

Serene Three is a native Windows match-three game with a dark board, color goals, and
quiet chimes. Match tiles to build cascades, unlock anchored pieces, and advance through
twists such as sideways gravity and double-value goal tiles.

**[Download the Windows x64 installer](https://github.com/ianrastall/serene-three/releases/latest/download/SereneThreeSetup.exe)**

![Serene Three in play, showing the match-three board, score, color goal, and challenge](docs/serene-three-in-play.png)

## Play

- **Swap** by dragging a tile or selecting two adjacent tiles. With the board focused, use the arrow keys and Space.
- **Show Hint** or press **H** to reveal a legal swap. An automatic hint appears after the configured idle delay and starts a slow score drain. A successful match stops it.
- **New Game** starts a 12 × 12 board in a wide window or an 8 × 8 board in a tall window. An existing board keeps its size while you resize the window.
- **Settings** controls the goal target, hint delay, portrait header size, and accent. **Sound** toggles chimes. The current run and best score save locally.

## Install

Run `SereneThreeSetup.exe` on 64-bit Windows 10 (1809 or later) or Windows 11.
Setup installs for the current user and adds **Serene Three** to Start. To keep it on
the taskbar, right-click the running icon and choose **Pin to taskbar**. Qt and the
Visual C++ runtime ship with the installer. [Windows support](https://doc.qt.io/qt-6.12/windows.html)

## Build from source

Serene Three uses Qt 6.12 Widgets and C++23 for its Titania MVVM interface, and a Rust
engine behind a C interface. The build uses MSVC 14.52, CMake 3.28 or later, Ninja,
vcpkg, and the Rust toolchain pinned in `rust-toolchain.toml`. Packaging uses Inno Setup 6.
The presets fetch the pinned Titania UI library. [Titania UI](https://github.com/ianrastall/titania-ui)

In an x64 developer PowerShell with the toolchain active and `VCPKG_ROOT` and
`Qt6_ROOT` set, run the following. On the Titania workspace machine, activate
`D:\titania\toolchain\Enter-Toolchain.ps1` to set up those tools and paths.

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
.\installer\build.ps1
```

The installer is written to `build\installer\SereneThreeSetup.exe`. The executable
`serene-three-cli.exe` supports `--version` and `--benchmark`. The DLL exposes a
versioned C ABI for creating a game, reading the board, requesting a hint, and making
a swap. [C header](core_c/include/serenethree_c.h) · [Architecture](docs/architecture.md)

The game code is MIT-licensed. The public release includes the matching Qt runtime sources.
[License](LICENSE) · [Third-party notices](THIRD_PARTY.md)
