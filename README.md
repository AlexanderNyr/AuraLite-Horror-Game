# AuraLite — *AnxietyHorror*

> *Nine quiet days in the mist.*

A first-person psychological horror game written from scratch in **C++17**
with **SDL2** and raw **OpenGL** (4.5 Core on supported desktop platforms,
OpenGL ES 3.2 on Android). Terrain, buildings, props, weather, audio, UI fonts
and shaders are generated at runtime; no external models, textures or sound
files are required.

> **Supported desktop platforms:** Windows and Linux. The current renderer
> requires OpenGL 4.5 Core / GLSL 4.50, so native macOS is not currently a
> supported target (macOS exposes OpenGL only through 4.1).

---

## Features

- Nine-day story loop with objectives, sleep transitions and an ending.
- First-person movement, stamina, fatigue, fear and enemies from Day 3.
- Procedural terrain, cabin, village, props, weather, textures, sky and audio.
- Forward PBR-inspired renderer with sun/moon, flashlight, fog and shadow maps.
- English, Russian and Spanish localization in `lang/*.lang`.
- Persistent save/settings data.
- Windows/Linux desktop and Android build configurations.

## Controls

### Desktop

| Action | Key |
|---|---|
| Move | `W` `A` `S` `D` |
| Look | Mouse |
| Sprint | `Shift` |
| Interact / confirm | `E` or `Enter` |
| Toggle flashlight | `F` (available on later days) |
| Release/capture mouse | `Esc` |
| Menu navigation | Arrow keys + `Enter` |

### Android

Gameplay uses virtual movement/look controls and action buttons. Full
menu/settings touch navigation is tracked in the stabilization plan and is not
yet complete; a physical keyboard/controller may be needed for all menu
options in the current build.

---

## Project structure

```text
.
├── CMakeLists.txt          # Desktop + Android native build
├── BUILDING.md             # Reproducible build and troubleshooting guide
├── build_windows.bat       # Windows Release build helper
├── lang/                   # en.lang, ru.lang, es.lang
├── src/                    # C++ game, rendering, audio, UI and persistence
├── android/                # Gradle project and SDLActivity integration
├── cmake/verify_sdl_metadata.py
└── third_party/glad/        # Desktop OpenGL loader
```

## Building

Read **[BUILDING.md](BUILDING.md)** for the complete supported-platform,
dependency and offline-build instructions.

Quick Linux build:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/AnxietyHorror
```

Quick Windows build: run `build_windows.bat` from a Developer Command Prompt
or a shell where CMake and a C++ compiler are available.

Quick Android build:

```bash
cd android
chmod +x gradlew
./gradlew assembleDebug
```

The Gradle wrapper **is committed** under `android/gradlew` and
`android/gradle/wrapper/`.

---

## SDL2 dependency policy

SDL 2.28.5 is used by both CMake and Gradle. The version and archive SHA-256
are checked for drift by:

```bash
python3 cmake/verify_sdl_metadata.py
```

Desktop CMake resolution order is explicit:

1. `-DANXIETYHORROR_USE_VENDORED_SDL=ON` uses
   `third_party/SDL2/` and fails if that checkout is absent.
2. Otherwise CMake looks for a system SDL2 package.
3. If no system package is found, CMake downloads SDL2 only when
   `ANXIETYHORROR_ALLOW_FETCHCONTENT=ON` (the default).

For a fully offline vendor build:

```bash
git clone --branch release-2.28.5 --depth 1 \
  https://github.com/libsdl-org/SDL.git third_party/SDL2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DANXIETYHORROR_USE_VENDORED_SDL=ON \
  -DANXIETYHORROR_ALLOW_FETCHCONTENT=OFF
cmake --build build --parallel
```

Android follows the same opt-in vendored SDL rule through CMake.

---

## The nine days

| Day | Objective |
|---:|---|
| 1 | Explore the valley and village. |
| 2 | Inspect the old well. |
| 3 | Gather 3 logs. |
| 4 | Gather 8 flowers. |
| 5 | Find an old tool to the west. |
| 6 | Collect 6 stones. |
| 7 | Search for rare herbs. |
| 8 | Finish preparations. |
| 9 | Return to the cabin and end the story. |

## Save data

- `anxietyhorror_save.dat`: current day, quest counters and flags.
- `anxietyhorror_settings.dat`: language, mouse sensitivity and view distance.

On Android both files use SDL app-private internal storage. The current save
format intentionally resumes at the start of a day rather than restoring the
exact player position, time or flashlight battery.

## Localization

Language files use `key = value` with `\n`, `\t`, `\r`, `\\`, `\#` and `\=`
escapes. Copy `lang/en.lang` to start a new translation, then extend the
explicit language list in `localization.cpp` and the settings selector.

## Current engineering status

The project builds on Linux and Windows in CI and has an Android APK build job.
It has no automated gameplay test suite yet. The complete audited defect
register and staged remediation work are maintained in
[`AURALITE_STABILIZATION_PLAN.md`](AURALITE_STABILIZATION_PLAN.md).

## License

All rights reserved 2026 AlexanderNyr.

## Credits

- Author: [@AlexanderNyr](https://github.com/AlexanderNyr)
- SDL2: windowing, input and audio
- GLAD: desktop OpenGL loader
- All game assets: generated by the project at runtime
