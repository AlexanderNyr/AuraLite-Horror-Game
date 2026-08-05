# Building AuraLite / AnxietyHorror

## Supported targets

| Target | Status | Graphics requirement |
|---|---|---|
| Windows | Supported | OpenGL 4.5 Core / GLSL 4.50 |
| Linux | Supported | OpenGL 4.5 Core / GLSL 4.50 |
| Android | Configured; device validation pending | OpenGL ES 3.2 |
| Native macOS | Not supported | The current desktop renderer requires OpenGL 4.5; macOS supports up to 4.1. |

## Desktop prerequisites

- CMake 3.16 or newer
- C++17 compiler: MSVC 2019+, GCC 9+ or Clang 10+
- OpenGL development/runtime packages and a driver exposing OpenGL 4.5 Core
- SDL2, either installed by the package manager, supplied in
  `third_party/SDL2`, or fetched by CMake

### Linux packages (Debian/Ubuntu example)

```bash
sudo apt-get update
sudo apt-get install -y \
  cmake ninja-build build-essential pkg-config \
  libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxi-dev libxinerama-dev libasound2-dev \
  libwayland-dev libxkbcommon-dev wayland-protocols
```

## SDL2 resolution and offline builds

CMake does not silently choose a vendored dependency. Its order is:

1. If `ANXIETYHORROR_USE_VENDORED_SDL=ON`, use `third_party/SDL2`.
2. Otherwise, try a system SDL2 CMake package/module.
3. Otherwise, download SDL2 2.28.5 when
   `ANXIETYHORROR_ALLOW_FETCHCONTENT=ON`.

Check CMake and Gradle SDL metadata before building:

```bash
python3 cmake/verify_sdl_metadata.py
```

### Default desktop build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### System SDL2 only, with network fetching forbidden

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DANXIETYHORROR_ALLOW_FETCHCONTENT=OFF
cmake --build build --parallel
```

The configure step fails clearly if no system SDL2 package is available.

### Vendored SDL2, fully offline after checkout

```bash
git clone --branch release-2.28.5 --depth 1 \
  https://github.com/libsdl-org/SDL.git third_party/SDL2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DANXIETYHORROR_USE_VENDORED_SDL=ON \
  -DANXIETYHORROR_ALLOW_FETCHCONTENT=OFF
cmake --build build --parallel
```

CMake deliberately fails if `ANXIETYHORROR_USE_VENDORED_SDL=ON` is selected
but `third_party/SDL2/CMakeLists.txt` does not exist.

## Running desktop builds

CMake copies `lang/` next to the desktop executable. Run from the build tree:

```bash
./build/AnxietyHorror
```

On Windows with a multi-config generator, use:

```bat
build\Release\AnxietyHorror.exe
```

The game needs a graphical session and a compatible OpenGL driver. A
headless/CI shell can compile it but cannot provide an interactive gameplay
smoke test by itself.

## Windows helper

Run `build_windows.bat`. It configures a Release build, stops on any failed
CMake/build/copy operation, and copies `AnxietyHorror.exe` to the repository
root only after confirming the output exists.

## Android prerequisites

- Java 17
- Android SDK API 33 and accepted SDK licenses
- Android NDK 25.2.9519653 (`r25c`)
- CMake 3.22.1 selected by Android Gradle Plugin
- Network access for Gradle/Maven/SDL fetches unless all required caches and
  dependencies are already present

The committed wrapper is Gradle 8.5. Build from `android/`:

```bash
chmod +x gradlew
./gradlew assembleDebug --no-daemon --stacktrace
```

Expected output:

```text
android/app/build/outputs/apk/debug/app-debug.apk
```

For native SDL2, pass CMake arguments through the Android Gradle/native build
configuration if an offline vendored build is required:

```text
-DANXIETYHORROR_USE_VENDORED_SDL=ON
-DANXIETYHORROR_ALLOW_FETCHCONTENT=OFF
```

Android device compatibility, lifecycle behavior and touch-only menu support
remain release-gated work described in `AURALITE_STABILIZATION_PLAN.md`.

## Troubleshooting

| Symptom | Action |
|---|---|
| `SDL2 was not found and network fetching is disabled` | Install SDL2 development files, allow FetchContent, or provide `third_party/SDL2` with the vendored option. |
| Desktop window/context cannot be created | Update GPU driver and verify OpenGL 4.5 Core support. The project currently has no lower-GL fallback. |
| Missing translated text | Run from the build output (where CMake copies `lang/`) or ensure `lang/` is alongside/above the executable. |
| No audio device | The game logs an SDL warning and continues silently; check OS audio routing/permissions. |
| Android SDK/NDK error | Install the exact SDK/NDK versions above and ensure Android Studio/Gradle can locate them. |
| Android SDL download checksum mismatch | Run `python3 cmake/verify_sdl_metadata.py`; CMake and Gradle must both declare SDL 2.28.5 with the same SHA-256. |
