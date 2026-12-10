# Serene Three architecture

| Target | Responsibility |
| --- | --- |
| Rust engine (`core/game`) | Board generation, scoring, special tiles, cascades, goals, challenges, twists, and validation of saved runs |
| `core` | C++ RAII interface to the Rust static library over a private C header |
| `core_c` | Versioned C ABI with opaque game handles and caller-owned tile buffers |
| `cli` | Release benchmark and version check without Qt |
| `viewmodels` | Selection, idle timing, animation frames, game commands, and ordered persistence via Titania settings |
| `app` | Dark Qt Widgets game view, keyboard and pointer input, settings, and Windows audio |

The window opens before it requests saved data. The Rust engine produces a bounded sequence
of board frames per move. The view model advances the frames with Qt timers so swaps and refills
animate while the window remains responsive. Saves store the completed board and the random
generator state. The Qt view has no Unity Spark or Lua dependency.

The process and Start shortcut share the AppUserModelID `Titania.SereneThree`. Native settings
and the game run live under `HKCU\Software\Titania\Serene Three`. The Windows install and
uninstall steps keep game data. The extracted Spark files serve as the port's reference.
The native save format starts with a version marker and is intended for new native runs.
