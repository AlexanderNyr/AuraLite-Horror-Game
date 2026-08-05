# Android build

AuraLite builds an Android APK through Gradle, Android NDK CMake and SDL2.
The project uses OpenGL ES 3.2 and targets API 33.

## Included configuration

- Root `CMakeLists.txt` builds SDL2 and native `libmain.so` for Android.
- `app/src/main/java/org/libsdl/app/` contains the SDL2 Java activity sources.
- `MainActivity.kt` extends `SDLActivity` and loads `SDL2` followed by `main`.
- `lang/*.lang` files are copied into packaged application assets.
- The Gradle wrapper is committed: `android/gradlew` and
  `android/gradle/wrapper/`.

## Required tools

- Java 17
- Android SDK API 33
- Android NDK 25.2.9519653 (r25c)
- Android CMake 3.22.1
- Gradle 8.5 through the committed wrapper

## Build

```bash
cd android
chmod +x gradlew
./gradlew assembleDebug --no-daemon --stacktrace
```

The debug APK is written to:

```text
app/build/outputs/apk/debug/app-debug.apk
```

## SDL2 dependency policy

SDL 2.28.5 is declared in both root CMake and Gradle. From the repository
root, verify they agree before a build:

```bash
python3 cmake/verify_sdl_metadata.py
```

Normal builds fetch native SDL2 through CMake when it is not otherwise
available. To force a local SDL2 checkout, create `third_party/SDL2` at the
repository root and pass these CMake arguments to the Android native build:

```text
-DANXIETYHORROR_USE_VENDORED_SDL=ON
-DANXIETYHORROR_ALLOW_FETCHCONTENT=OFF
```

With the vendored flag selected, CMake fails rather than downloading when the
checkout is absent. This makes offline build intent explicit.

## Current validation status

The Gradle configuration has a CI APK build job. Physical-device validation
for lifecycle behavior, GLES performance and complete touch-only menu
navigation is planned work; see `../AURALITE_STABILIZATION_PLAN.md`.
