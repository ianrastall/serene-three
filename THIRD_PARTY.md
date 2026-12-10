# Third-party components

| Component | Use | License |
| --- | --- | --- |
| Qt 6.12.1 | Qt Base and Qt SVG DLLs and plugins | LGPL-3.0, with component notices in the corresponding source |
| Microsoft Visual C++ x64 runtime | Runtime DLLs from the MSVC redistributable directory | Microsoft Visual Studio redistributable terms |
| Titania UI v0.7.0 | Theme, settings, icons, build and installer tooling | The Unlicense |
| Catch2 v3 | Tests only | BSL-1.0 |
| vcpkg | Build-time dependency resolution | MIT |

The Windows installer includes the LGPL-3.0 and GPL-3.0 license texts. Qt is dynamically
linked. You may replace the packaged Qt DLLs and plugins with compatible, modified builds
and debug those changes. This release uses the unmodified Qt Company binaries for x64
Windows. [Qt open-source licensing](https://www.qt.io/development/open-source-lgpl-obligations)

The corresponding Qt Base and Qt SVG 6.12.1 archives are available alongside
`SereneThreeSetup.exe`, with SHA-256 checksums for each asset. The source archives
include the upstream build files and component license texts.
[Serene Three release assets](https://github.com/ianrastall/serene-three/releases/latest)
