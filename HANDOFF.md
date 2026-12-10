# Serene Three 0.1.1

10 December 2026

This is the first public release of the native port of the Unity Spark game. It uses Titania UI
v0.7.0, Qt Widgets 6.12, C++23 under MSVC 14.52, and Rust 1.99.1. All eight checks passed in
both presets against the pinned Titania UI tag. The upgrade from the local 0.1.0 build
preserved the saved run and preferences byte for byte. The installed app passed its smoke
test without the Qt SDK, and launched from its Start shortcut. Setup is unsigned.

The release includes the Qt Base and Qt SVG 6.12.1 sources alongside the Windows installer.
The Qt archives match the SHA-256 digests published with the upstream release.

## Release performance

Run `build\windows-msvc-release\bin\serene-three-cli.exe --benchmark`. The corpus uses seeds 1–20
for each width and executes 100 hinted moves per seed with a goal target of 20. A single thread
runs board creation, hint search, move resolution, and per-move frame copying. Checksums combine
final scores and frame counts.

| Board | Moves | 0.1.0 baseline | 0.1.1 total | 0.1.1 mean per move | 0.1.1 checksum |
| --- | ---: | ---: | ---: | ---: | ---: |
| 8 × 8 | 2,000 | 22.68 ms | 23.50 ms | 11.75 µs | 133966 |
| 12 × 12 | 2,000 | 45.00 ms | 46.10 ms | 23.05 µs | 255942 |

The 8 × 8 checksum changed because reshuffles now preserve special tiles.

## App icon

The Windows icon is in [app/resources/app.ico](app/resources/app.ico), with eight sizes from 16 to
256 px derived from [the imagegen master](app/resources/serene-three.png). It was made with the
built-in imagegen tool using this prompt.

> Create the final standalone Windows app icon asset for Serene Three, a calm original match-three puzzle. A single squircle of midnight charcoal, inside it four large smooth matte ceramic game tiles arranged in a clear 2 by 2 grid with crisp narrow gaps: sage green, slate blue, dusty terracotta, warm ochre. Distinguish the tiles by bold and simple inset motifs such as a circle or diamond, soft quiet kiln-fired texture at full size only. Small-size legibility is paramount. Dead straight front-on, flat, centered, symmetrical app-icon silhouette, fill about 91% of the square with the squircle. Outside has fully transparent alpha. Crisp outline, soft inset shading, restrained contrast, no type, no letters, no words, no stripes or protrusions, no external drop shadow.
