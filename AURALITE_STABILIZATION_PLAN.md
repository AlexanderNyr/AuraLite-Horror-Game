# AuraLite / AnxietyHorror — Stabilization, Correctness and Release Plan

## Status: IN PROGRESS 🔧 (S1–S3 complete; S4–S8 planned)

**Baseline:** `da413f6` on `main` (audited 2026-08-05)
**Target:** a reproducibly buildable, playable and test-gated desktop + Android
release of AuraLite / AnxietyHorror.

This is a corrective engineering plan, not a feature roadmap. The project is a
compact C++17 SDL2/OpenGL game with approximately 5.4k lines of first-party
C++ and one large `Game` class. Its procedural-content approach is sound, but
several cross-platform, visual, input, persistence and verification defects
must be resolved before adding further gameplay systems.

The audit combined: full source/build-script review, successful Linux Release
configuration and build with CMake/Ninja, dependency inspection, Cppcheck, and
manual code-path tracing. “Confirmed” means the defect follows directly from
the checked code or was reproduced by the build; “risk” means it needs a
runtime/device test before being promoted to a confirmed defect. The plan does
**not** claim that static review can prove the absence of every runtime,
driver-specific or gameplay-design issue.

---

## Phase overview

| Phase | Scope | Status |
|---|---|---|
| S1 | Build, platform contract and dependency reproducibility | DONE ✅ |
| S2 | Automated verification foundation and observability | DONE ✅ |
| S3 | Core game-state, progression, persistence and collision correctness | DONE ✅ |
| S4 | Rendering pipeline, lighting, fog, weather and GPU-resource correctness | PLANNED 📋 |
| S5 | Input, UI, localization, accessibility and mobile interaction | PLANNED 📋 |
| S6 | Audio reliability, performance and frame-time stability | PLANNED 📋 |
| S7 | Android production readiness and device validation | PLANNED 📋 |
| S8 | Architecture hardening, release qualification and maintenance gates | PLANNED 📋 |

### Recommended merge order

**S1 → S2 → S3/S4 in parallel → S5 → S6 → S7 → S8.**

S1 establishes what the supported platforms actually are. S2 lands a test and
validation gate before corrective work expands. S3 and S4 have little direct
file overlap after the harness exists, so they may proceed in parallel. Android
must merge only after the portable core and rendering contracts are stable.

---

# Confirmed defect register

The following items are the baseline backlog. Each phase below owns the
corresponding IDs and must either fix them, explicitly reclassify them as an
accepted limitation, or split them into a separately tracked issue with a
reproduction case.

| ID | Severity | Area | Finding | Evidence / consequence |
|---|---|---|---|---|
| B-01 | Critical | Lighting/weather | `Game::setupDaySettings()` assigns the selected day palette to `base*Color`, then `Game::setupWeather()` overwrites those fields from `ambientColor`, `dirLightColor` and `fogColor` before `applyTimeOfDay()` calculates them. | The first initialized day starts from zero-initialized runtime colours; later days can inherit the previous day’s evaluated palette instead of their declared palette. Day-specific lighting/fog is incorrect. |
| B-02 | High | Weather rendering | Rain is generated as two vertices / two indices per drop, but `Mesh::draw()` always invokes `glDrawElements(GL_TRIANGLES, ...)`. | The declared line rain cannot be rendered as lines; index groups are not valid intended rain primitives. |
| B-03 | High | Billboard fog | The billboard shader needs `fogColor`, `fogStart` and `fogEnd`; `drawBillboard()` does not set them. It calculates `length(itemPos)` instead of player-to-item distance. | Billboard fog is driven by default uniforms and world-origin distance rather than camera distance; fog is visibly incorrect/undefined for flowers. |
| B-04 | High | Billboard fog | Billboard fog interpolation is not clamped after multiplication by `fogDensity`. | On later/high-density days `mix()` can extrapolate beyond the intended colour range. |
| B-05 | High | Enemy rendering | `Enemy::opacity` is updated for ghosts but never supplied to the main shader or used in the draw path. | Ghost distance fading has no effect; ghosts render at mesh alpha regardless of the calculated opacity. |
| B-06 | High | Cross-platform desktop | README advertises macOS, while desktop startup requests an OpenGL 4.5 core context and shaders are compiled as GLSL `#version 450 core`. | Native macOS supports OpenGL only through 4.1; the documented macOS build/run contract is false without a compatibility path. |
| B-07 | High | Build reproducibility | README says a checkout in `third_party/SDL2/` is used by CMake. The desktop CMake branch does not check that path and instead falls through to `FetchContent`. | Confirmed by the successful Linux build: SDL2 was fetched to CMake’s `_deps` tree despite a local SDL2 checkout. Offline/vendor desktop builds do not work as documented. |
| B-08 | High | Android build | Android Gradle’s SDL archive checksum differs from the checksum in CMake, whose archive verification succeeded. Gradle has `...2123d4d2...`; CMake has `...2123c4d2...`. | If the Java SDL download task is activated (the committed Java marker is absent), it will reject the official archive. |
| B-09 | High | Android UX | Menu and settings have no touch navigation UI or touch-navigation event mapping. Virtual joysticks/buttons are rendered only in gameplay. | A touch-only Android user cannot visibly choose Settings/Exit or navigate menu choices; the invisible action region can only activate the current selection. |
| B-10 | Medium | Rendering | Translucent ghosts are rendered with blending but depth writes remain enabled; ghost order is not sorted. | Transparent objects can occlude later transparent/opaque fragments incorrectly and exhibit sorting artifacts. |
| B-11 | Medium | GPU performance | Rain/snow mesh buffers are allocated as `GL_STATIC_DRAW` then completely rewritten through `glBufferSubData` every update. | Preventable streaming-buffer stalls, especially on mobile GPUs. |
| B-12 | Medium | Rendering resilience | Return values from shader compilation and both shadow-map initializations are ignored. The comment promises graceful fallback but no fallback state is implemented. | A shader/FBO failure allows subsequent rendering with invalid programs/textures rather than a controlled diagnostic/degraded mode. |
| B-13 | Medium | Shader correctness | The flashlight shadow shader hardcodes a texel size separately from `ShadowMap::size`; sun and flashlight sizes are embedded in shader source. | Future shadow resolution changes silently produce incorrect PCF kernel sizes. |
| B-14 | Medium | Gameplay | README says fatigue accumulates during a day; code assigns fatigue from day number in `setupDaySettings()` and never increases it during gameplay. | User-facing mechanics documentation and actual challenge model diverge. |
| B-15 | Medium | Gameplay | Day 8 has no completion condition beyond returning to the cabin; its “finish gathering everything” objective does not check any resources/flags. | The day can be skipped immediately, making its stated objective misleading. |
| B-16 | Medium | Audio realtime safety | The SDL audio callback takes a mutex also used by the main thread, generates random noise and erases vector entries from `activeSounds`. | Lock contention and callback-time container mutation/deallocation can produce audio glitches under load. |
| B-17 | Medium | Save safety | Save/settings writes delete the old file before `std::rename`. | A crash or failed replacement in the delete→rename interval can lose the only save/settings file. It is not atomic on all supported platforms. |
| B-18 | Medium | Input/interaction | Interaction is sampled as `actionPressed || key-is-held`; one held key can trigger multiple nearby interactions across update frames. | Interaction semantics are not edge-triggered and are fragile for clustered objects/state transitions. |
| B-19 | Medium | Documentation | README and Android README say the Gradle wrapper may be absent, but the wrapper is committed. README also describes local SDL behavior not implemented on desktop. | Setup instructions drift from the actual tree. |
| B-20 | Medium | Quality assurance | No unit, integration, headless gameplay, shader-validation or runtime smoke tests exist. CI only attempts builds. | Regressions in quests, save migration, math, parsing, rendering state and Android interaction have no gate. |
| B-21 | Low | Maintainability | `Game` owns states, quests, input, collision, enemies, weather, rendering submission and menu handling. | High coupling makes fixes risky; systems cannot be tested in isolation. |
| B-22 | Low | Maintainability | Static analysis reports a shadowed `dt` local in the Day 5 branch, plus minor dead/redundant code and naming inconsistencies. | No direct runtime failure is proven, but this harms reviewability and makes future logic mistakes more likely. |
| B-23 | Risk | Android packaging | Manifest/resource/theme and native build should be validated by an actual SDK/NDK build and installation. | Not confirmed in this Linux-only audit because the required Android toolchain/device was unavailable. |
| B-24 | Risk | Device compatibility | Two depth maps (2048² and 1024²), procedural textures, full scene depth passes and high draw count may exceed practical budget on some target Android devices. | Requires measured GPU timings and physical-device testing; no budget or quality tiers exist. |

The Cppcheck output additionally contains style findings (C-style casts,
parameter-name drift, redundant condition, non-explicit constructors) and one
false-positive-looking warning around pointers to static Cyrillic glyph arrays.
These are not treated as release-blocking bugs by themselves. S8 decides which
warnings become policy failures after the correctness work is complete.

---

# Phase S1 — Build, Platform Contract and Dependency Reproducibility

**Objective:** make every advertised build target truthful, reproducible and
explicit about its graphics/API requirements. A developer must be able to
choose either system SDL2 or the vendored SDL2 source without the build system
silently choosing a different dependency path.

### Status: DONE ✅

### What changes

#### 1. Define the desktop support matrix

- Decide and document one of the following supported contracts:
  - **Windows + Linux only:** retain OpenGL 4.5 / GLSL 450 and remove macOS
    from all build claims; or
  - **Windows + Linux + macOS:** lower the desktop baseline to an API/GLSL
    pair macOS can actually provide (normally OpenGL 4.1 / GLSL 410), or add
    a separate shader/profile path.
- Audit every used OpenGL function and shader feature before lowering a
  version. The current code appears not to require OpenGL-4.5-only rendering
  features, but this must be proven by compilation and runtime tests, not
  assumed.
- At startup print the negotiated GL version, GLSL version, renderer/vendor,
  max texture size, max texture units, max framebuffer samples and selected
  quality tier.
- Fail with a useful localized error message if the negotiated context cannot
  meet the documented minimum.

#### 2. Make SDL dependency selection deterministic

- Add a single CMake option such as:

```cmake
option(ANXIETYHORROR_USE_VENDORED_SDL "Use third_party/SDL2" OFF)
```

- Resolution order must be documented and testable:
  1. explicitly selected vendored checkout;
  2. explicitly supplied system package;
  3. `FetchContent` only when network fetching is permitted;
  4. otherwise a clear configure-time failure.
- Use the same SDL version and SHA-256 value in CMake and Gradle; define that
  value once where practical or add a small consistency check that compares
  the two declarations.
- Do not commit build outputs. Keep `third_party/glad` and the intentionally
  vendored SDL2 source identifiable with version/license metadata.

#### 3. Repair build documentation and scripts

- Correct README and `android/README.md` statements about the wrapper.
- Document the actual desktop GL support policy, exact CMake/NDK/SDK/Java
  versions, SDL source policy and offline-build procedure.
- Make Windows scripts return non-zero on configuration/build/copy failure;
  do not rely solely on log text.
- Add a `BUILDING.md` troubleshooting table for missing GL context,
  unsupported driver, missing `lang/` directory, audio-device failure and
  Android SDK/NDK mismatch.

### Test gate

- **CMake matrix:** system SDL and vendored SDL configure/build successfully;
  an offline configuration with neither source available fails at configure
  time with the intended message.
- **Platform matrix:** Linux build always required; Windows required in CI;
  macOS either builds/runs a smoke test or is removed from public support.
- **Dependency integrity:** a CI script compares SDL version/hash declarations
  in CMake and Gradle and fails on drift.
- **Documentation check:** command snippets in documentation run in CI or are
  maintained as tested scripts.

### Definition of Done

- [x] README/BUILDING now state Windows/Linux as the supported desktop targets and explicitly exclude current native macOS support because the renderer requires OpenGL 4.5 / GLSL 4.50.
- [x] Desktop CMake honors `ANXIETYHORROR_USE_VENDORED_SDL=ON`; a Linux Release build passed using the downloaded SDL 2.28.5 checkout with network fetching disabled.
- [x] `cmake/verify_sdl_metadata.py` enforces the same SDL 2.28.5 version/SHA-256 in CMake and Gradle; it is required by GitHub Actions before platform jobs.
- [x] Windows helper failure propagation and build documentation were updated.
- [ ] Windows CI execution and Android clean SDK/NDK build remain external CI/device validation, tracked under S7.

### Deliverable

`patches/AURALITE_S1_build_contract.patch`

---

# Phase S2 — Automated Verification Foundation and Observability

**Objective:** create the safety net before large code corrections. The game
must gain testable logic boundaries, reproducible scenario tests, validation
builds and enough diagnostics to turn a player report into a fixable defect.

### Status: DONE ✅

### What changes

#### 1. Split testable pure logic from SDL/OpenGL code

Create small no-GL/no-SDL modules (or equivalent namespaces) for:

- day/quest requirement evaluation;
- save-data validation and migration;
- settings validation;
- terrain-height determinism and map-bound rules;
- collision resolution inputs/outputs;
- time-of-day palette calculation;
- weather selection and modifiers;
- UTF-8 `.lang` parsing/unescaping.

Do not attempt a full engine rewrite in this phase. The goal is a seam for
tests, not a new entity-component system.

#### 2. Add unit and scenario tests

- Use CTest with a lightweight C++ test executable; avoid a network-only test
  dependency unless it is vendored/pinned.
- Add deterministic test seeds for terrain/weather/enemy placement.
- Build a scripted gameplay scenario runner that can exercise state changes
  without a display: new game → each day’s objective → save/load → ending;
  game-over → restart; corrupt-save recovery; settings persistence.
- Add language parity checks: exactly the same keys in `en`, `ru`, `es`; no
  duplicate keys; all escape sequences parse; all configured language files
  load.

#### 3. Add development diagnostics

- Debug-only OpenGL callback / `glGetError` checkpoints around initialization,
  shader compile/link, FBO setup and frame passes.
- Structured startup/build info and a `--diagnostics` command-line mode that
  emits versions, paths and selected settings without launching a full game.
- Add a development debug overlay for frame time, update/render timings,
  draw/triangle count, GL memory estimates, player state, quest state, fog,
  weather and enemy count.

### Test gate

- `ctest --output-on-failure` runs logic, parser, save and scenario tests.
- A deliberately malformed save and malformed `.lang` file are asserted to
  fail safely without a crash or undefined progress.
- Shader compilation/FBO failure paths are injectable in a test build and
  produce controlled errors rather than continuing with invalid GL objects.
- CI publishes test results and diagnostic logs for failed builds.

### Delivered

- CTest is enabled for non-Android desktop builds.
- `AnxietyHorrorCoreTests` tests the real `SaveSystem`, `SettingsSystem` and
  `Localization` implementations without creating an SDL window or GL context.
  It covers valid round trips, malformed fields, settings clamping, locale
  selection, fallback translation and escape decoding.
- `tests/check_lang_parity.py` rejects malformed, duplicate, missing and extra
  localization keys against `en.lang`; it is registered as a CTest.
- Linux CI runs `ctest --output-on-failure` after the build.
- `AnxietyHorror --diagnostics` provides a no-window build-target/path summary.

**Scope adjustment:** a real nine-day/game-over scenario runner requires the
quest and state-machine extraction scheduled for S3. Implementing a duplicate
standalone progression model in S2 would test different logic from the shipped
`Game` class. S3 therefore owns the end-to-end scenario gate and must add it
as part of making quest flow testable.

### Definition of Done

- [x] Persistence and localization services are tested without SDL/OpenGL.
- [x] Malformed save/settings input, boundaries and localization parsing have
      regression coverage.
- [x] Localization key parity is a CTest and Linux CI gate.
- [x] A no-window diagnostics command is available for build/support reports.
- [ ] The nine-day happy path and game-over/restart scenario gate is carried
      explicitly into S3, where it will exercise the production quest flow.

### Deliverable

`patches/AURALITE_S2_test_foundation.patch`

---

# Phase S3 — Core Game-State, Progression, Persistence and Collision Correctness

**Objective:** make a playthrough logically coherent and recoverable. Every
objective must have an explicit requirement, every input action must be
edge-triggered, and saved state must be internally valid and safely written.

### Status: DONE ✅

### What changes

#### 1. Make progression data explicit

- Replace scattered day-specific checks with a `DayDefinition`/quest table:
  day number, intro key, objective key, requirements, interactable targets,
  completion condition and next state.
- Decide Day 8’s real requirement. Either encode a meaningful preparation
  condition (e.g. prior objective flags) or change its text/design so that an
  immediate sleep is intentional and clear.
- Ensure completing Day 9 cannot accidentally wrap to Day 1 through generic
  day-advance logic; ending reset must be a separately tested transition.
- Replace hard-coded English HUD text such as `Day X / 9` and action labels
  with localization keys or deliberately mark them as language-independent.

#### 2. Repair player condition mechanics

- Define fatigue as one of two deliberate models:
  - **within-day accumulation:** increase while active/sprinting/night-time,
    recover on sleep; or
  - **day difficulty baseline:** rename/document it as such.
- Update README, tooltips and UI to match the selected model.
- Keep all numeric tuning constants in named configuration values with
  comments in gameplay units rather than scattered literals.

#### 3. Repair interaction and input semantics

- Convert interact/flashlight/menu actions to per-frame edge events;
  held keys must not repeatedly execute a one-shot action.
- Give interactables a priority/nearest-target policy and visible prompt.
- Verify a single action cannot collect multiple objects from one frame unless
  that is an explicit design choice.
- Clear/ignore stale action events across state transitions.

#### 4. Strengthen save/settings behavior

- Add `version` validation, unknown-field tolerance, required-field defaults,
  range checks and explicit corruption handling.
- Persist only what is promised; either add position/time/battery persistence
  or state clearly in UI/documentation that resume starts a fresh morning.
- Implement platform-appropriate replacement semantics: write temp in the
  same directory, flush/close, atomically replace where supported, preserve
  old file on failure, and report failure to the player/log.
- Add a reset/delete-save operation in Settings/Menu with confirmation.

#### 5. Validate world and collision rules

- Test spawn points, quest items, cabin door and every village house door
  against collision geometry.
- Keep collision shapes derived from the same declarative object definitions
  as visual placement where possible; avoid separate hand-maintained position
  lists drifting apart.
- Define and test enemy world bounds, terrain placement and interactions with
  obstacles; decide whether enemies intentionally ignore collision.

### Delivered

- Added a production `progression` module with a pure `ProgressionState` and
  `canAdvanceFromDay()` rules for all nine days. `Game` now consults that
  module before sleeping/advancing from Days 2–8.
- Day 8 now requires every prior preparation (well, 3 logs, 8 flowers, tool,
  6 stones and herb) and reports a localized blocked/completed objective.
- Interaction is edge-triggered from SDL key/touch events; held keys can no
  longer repeat one-shot pickups or state transitions.
- Fatigue now accumulates during a day (with faster sprinting accumulation) on
  top of the configured day baseline.
- Save/settings replacement no longer deletes the old destination first:
  POSIX uses same-directory atomic `rename`; Windows uses `MoveFileEx` with
  replacement/write-through semantics.
- Core tests exercise all progression gates, including the Day 8 non-skip
  rule, and overwrite an existing save to verify replacement behavior.

### Test gate

- [x] Pure production progression rules cover all nine-day advance decisions.
- [x] Day 8 is blocked until every required earlier objective is complete.
- [x] Core test suite verifies save replacement and malformed-field behavior.
- [x] Localization parity covers the new Day 8 objective key in all languages.
- [ ] Full SDL-driven interaction/collision scenarios require a headless game
      harness and remain an S8 release-qualification gate.

### Definition of Done

- [x] B-14, B-15, B-17 and B-18 are fixed in the production path and covered
      by core rules/persistence tests where deterministic testing is possible.
- [x] Quest advancement requirements are extracted into a testable production
      module rather than duplicated in tests.
- [x] Player-visible Day 8 and fatigue behavior are reflected in code and
      localized objective text.
- [ ] Doorway/world collision integration tests are retained as a release gate
      under S8; this phase did not alter collision geometry.

### Deliverable

`patches/AURALITE_S3_gameplay_correctness.patch`

---

# Phase S4 — Rendering Pipeline, Lighting, Fog, Weather and GPU Correctness

**Objective:** repair all known visible rendering defects and turn rendering
setup into a failure-aware, quality-tiered pipeline suitable for desktop and
mobile constraints.

### Status: PLANNED 📋

### What changes

#### 1. Fix environment-state ownership first

- Establish one authoritative environment structure containing day palette,
  evaluated ambient/directional/fog colours, sun/moon state, fog ranges,
  weather modifiers and quality settings.
- `setupDaySettings()` must set the base palette exactly once; weather may
  derive a modifier from it but must not overwrite it from stale evaluated
  frame values.
- Add a pure unit test for morning/noon/night palettes for every day and
  weather type. This directly closes B-01.

#### 2. Give meshes an explicit primitive and usage contract

- Extend `Mesh` with topology (`GL_TRIANGLES`, `GL_LINES`, optionally points)
  and buffer usage (`static`, `dynamic`, `stream`), or create a dedicated
  particle batch type.
- Draw rain as lines, snow as camera-facing quads/instances, and allocate
  per-frame particle buffers with an appropriate streaming strategy.
- Remove the current hidden assumption that every index list is triangles.

#### 3. Repair fog and transparency

- Pass all billboard fog uniforms every draw or group billboard rendering in
  a render pass that binds common camera/environment uniforms once.
- Compute fog from `length(camera.position - itemPos)` and clamp the final
  fog interpolation factor.
- Pass ghost opacity to a shader uniform or per-instance colour; use it in
  fragment alpha and define a near/far fade curve.
- Render translucent geometry with depth testing enabled, depth writes
  disabled, and deterministic back-to-front ordering when necessary. Restore
  GL state through scoped/pass-level state management.

#### 4. Make shadows and failure paths robust

- Carry shadow-map resolution as a uniform (or derive texel size from texture
  metadata) instead of hardcoding 2048/1024 in GLSL.
- Check every shader compile/link and FBO initialization result. If a shadow
  map fails, disable that shadow contribution deliberately and report it;
  never sample an invalid object as a “graceful fallback.”
- Add a quality tier that controls shadow-map resolutions, PCF samples,
  particle count, texture resolution, tree draw distance and view distance.
- Measure and document the default GPU memory budget, including both depth
  maps and procedural textures.

#### 5. Validate shaders and render output

- Keep shader source in dedicated `.glsl` files or preserve embedded sources
  with an extraction/validation tool. Compile both desktop and GLES variants
  during CI.
- Add offscreen/screenshot regression scenes for: clear day, fog, rain, snow,
  sunset/night, flashlight, flowers/billboards, ghosts and shadow failure
  fallback. Use tolerances appropriate for GPU variance.

### Test gate

- Rain test asserts `GL_LINES`/the intended primitive count; weather buffers
  are allocated with a dynamic/stream usage policy.
- Uniform-capture or render regression test proves billboard fog changes with
  camera distance, not world-origin distance.
- Ghost test proves opacity is zero/low/high at the specified distances.
- Fault-injected shader/FBO failures produce a readable diagnostic and a
  playable reduced-quality frame.
- GPU timing budget is recorded for low/medium/high quality on at least one
  supported desktop GPU and one physical Android device.

### Definition of Done

- [ ] B-01 through B-05 and B-10 through B-13 are fixed with tests.
- [ ] Weather primitive rendering is semantically correct and mobile-safe.
- [ ] Every shader/FBO resource has checked initialization and cleanup.
- [ ] Quality tiers prevent unsupported/default-heavy settings from being
      forced on low-end devices.

### Deliverable

`patches/AURALITE_S4_rendering_pipeline.patch`

---

# Phase S5 — Input, UI, Localization, Accessibility and Mobile Interaction

**Objective:** ensure the full game can be played using each supported input
method, that menus explain the actual controls, and that text/UI remain
readable across languages and display sizes.

### Status: PLANNED 📋

### What changes

#### 1. Introduce an input action layer

- Map keyboard, mouse, touch and future controller input to named actions:
  move, look, sprint, interact/confirm, back/cancel, menu navigation,
  flashlight and language/settings actions.
- Separate pressed/released/held state; gameplay movement can be held while
  menu confirmation remains pressed-only.
- Handle focus loss and mouse capture transitions predictably. Escape should
  have a documented pause/back behavior instead of only toggling relative
  mouse mode on desktop.

#### 2. Deliver complete touch UI

- Add visible touch controls for menu navigation, settings adjustment,
  confirm and back/cancel, not only gameplay joysticks.
- Scale all touch hit regions from safe-area-aware screen dimensions; avoid
  fixed pixels such as `95`, `150` and `310` as the sole placement rule.
- Add Android back-button behavior: cancel submenu → menu → confirmation to
  exit, respecting SDL/Android lifecycle.
- Test touch-only new game, continue, settings changes, gameplay interaction,
  flashlight and ending.

#### 3. Make UI/localization robust

- Replace fixed offsets for centered text with measured text layout/wrapping.
- Add a minimum text scale, high-contrast option, HUD scale, subtitles/text
  speed if narrative text is expanded, and remappable desktop key bindings.
- Preserve the bitmap font approach if desired, but explicitly test all
  supported Cyrillic glyphs, punctuation and line wrapping. Unsupported
  codepoints must fall back predictably.
- Correct displayed language names (`Español`) if the glyph/font policy
  supports it; otherwise use a deliberate supported spelling and document
  the limitation.
- Localize all runtime-visible strings, including day count, action labels,
  errors and diagnostics shown to players.

### Test gate

- Touch-only automated/manual checklist covers every menu and gameplay state.
- Resolution matrix: 16:9, 16:10, ultrawide, small phone and tablet
  landscape; no essential control or text may be offscreen.
- Localization parity test runs in S2; screenshot/manual review verifies
  English, Russian and Spanish readability.
- Input test proves focus-loss releases held movement/action states.

### Definition of Done

- [ ] B-09 is fixed; a touch-only player can start, configure, play, finish
      and exit the game.
- [ ] Controls shown in UI/README match actual action bindings.
- [ ] Text remains legible and not clipped across supported layouts/languages.
- [ ] Accessibility settings have documented defaults and persistence.

### Deliverable

`patches/AURALITE_S5_input_ui_accessibility.patch`

---

# Phase S6 — Audio Reliability, Performance and Frame-Time Stability

**Objective:** remove realtime-audio hazards and establish measurable CPU/GPU
frame budgets without compromising the intentionally procedural audiovisual
style.

### Status: PLANNED 📋

### What changes

#### 1. Make audio callback realtime-safe

- Replace the callback/main-thread shared mutex with a lock-free snapshot,
  double-buffered parameter state, or SDL audio-device lock strategy that
  does not block the realtime callback on arbitrary main-thread work.
- Replace callback-time `std::vector` erase/allocation behavior with a fixed
  bounded voice pool or command queue drained safely outside the callback.
- Store/use the actual obtained audio format/rate, or explicitly reject a
  nonconforming device format and log why.
- Seed/own procedural noise state deterministically and independently of
  unrelated game randomness.
- Define voice limits and clipping/mixing policy; ensure rapid pickup events
  cannot allocate unbounded work or crackle.

#### 2. Establish performance ownership

- Profile initialization (procedural terrain/textures/meshes), update,
  shadow passes, world pass, UI, particle updates and audio separately.
- Add frustum/distance batching or instancing where measured results justify
  it, beginning with trees and particles.
- Reduce avoidable per-draw uniform/state churn after S4 establishes render
  passes.
- Keep deterministic simulation separate from performance optimizations so
  scenario tests remain stable.

#### 3. Define quality and frame pacing behavior

- Connect the S4 quality tiers to a persistent settings UI.
- Use measured presets rather than only a “view distance multiplier.”
- Handle minimized/backgrounded windows and Android lifecycle pause/resume
  without accumulating huge timing jumps or continuing expensive audio/render
  work unnecessarily.

### Test gate

- Audio stress test triggers more events than the voice pool capacity and
  asserts bounded behavior with no allocation in the callback (instrumented
  build).
- Thread-sanitizer/helgrind-style run, where supported, reports no audio
  state data race.
- Performance report records p50/p95 frame time and audio underruns for each
  quality tier.
- Long-running soak test (minimum 30 minutes scripted movement/weather/audio)
  reports stable memory/resource counts and no GL errors.

### Definition of Done

- [ ] B-11 and B-16 are fixed or documented with measured, accepted limits.
- [ ] Audio callback performs no blocking lock or dynamic container mutation.
- [ ] Quality settings are user-selectable, persistent and benchmarked.
- [ ] A soak/performance report is attached to the release candidate.

### Deliverable

`patches/AURALITE_S6_realtime_and_performance.patch`

---

# Phase S7 — Android Production Readiness and Device Validation

**Objective:** turn Android support from an unverified configuration into a
real, installable and touch-complete target with a controlled native build,
packaged assets and device-level validation.

### Status: PLANNED 📋

### What changes

#### 1. Repair and pin the Android build

- Fix B-08’s Gradle SHA-256 and enforce shared SDL version/hash validation
  from S1.
- Build with the declared Java 17, SDK 33, NDK 25.2.9519653 and CMake 3.22.1
  in CI and locally from a clean Gradle cache.
- Verify manifest package/namespace/activity, icon resources, AppCompat
  theme, generated language assets and native library packaging using
  `aapt2`/APK inspection.
- Ensure Gradle’s `downloadSDL2` task accurately states and performs its
  implementation (it currently uses `URL` stream APIs despite documentation
  mentioning `curl`).

#### 2. Validate lifecycle and GLES behavior

- Test first install, launch, rotation/configuration handling, background /
  resume, audio focus loss/regain, Android back navigation and process death.
- Compile/validate GLES 3.2 shaders on a physical device; check shadow FBO
  completeness and texture formats/capabilities.
- Implement feature/quality fallback when a device cannot sustain two shadow
  maps or the chosen texture/particle budget.
- Verify save/settings path behavior in app-private storage and clear-data
  reset behavior.

#### 3. Establish target device tiers

- State minimum supported GPU/API characteristics beyond `minSdk 24`.
- Test at least: a low/mid-tier GLES 3.2 Android phone, a higher-tier phone,
  and a tablet/large landscape device if tablets are claimed.
- Record FPS/frame-time, thermal behavior, memory, input usability and APK
  install size for each tier.

### Test gate

- Clean CI Android build produces an APK and verifies its manifest, native
  libraries and `assets/lang/*.lang` contents.
- Device smoke checklist: touch-only full path, background/resume, save/load,
  flashlight, rain/snow, game-over and ending.
- GLES diagnostics contain no shader compile/FBO errors on target devices.
- Performance/thermal results meet the tier-specific preset budget.

### Definition of Done

- [ ] B-08 and B-23 are closed by a clean Android build and installed-device
      validation.
- [ ] B-09 is validated on physical touch hardware, not only by code review.
- [ ] Android support statement names tested devices/tiers and known limits.
- [ ] APK build is a required CI artifact, not an aspirational job.

### Deliverable

`patches/AURALITE_S7_android_readiness.patch`

---

# Phase S8 — Architecture Hardening, Release Qualification and Maintenance Gates

**Objective:** make the repaired project maintainable. This phase contains the
limited refactor required to stop the `Game` god-class from reintroducing the
same defects, then qualifies a release candidate with CI, static analysis and
player-facing documentation.

### Status: PLANNED 📋

### What changes

#### 1. Refactor by responsibility, not by fashion

Move behavior incrementally out of `Game` while preserving tested public
behavior:

- `GameFlow` / `QuestSystem`: state machine, day definitions, objectives;
- `WorldSystem`: procedural world data, placement, colliders, collectibles;
- `EnvironmentSystem`: weather, celestial cycle and palette evaluation;
- `EnemySystem`: spawning, update and fear model;
- `RenderSystem`: GL resources, render passes, quality profile;
- `InputSystem`: action mapping and device adapters;
- `PersistenceService`: save/settings serialization and replacement;
- `AudioSystem`: realtime-safe synth command interface.

`Game` becomes an orchestrator. Do not combine this refactor with unrelated
new gameplay content. Preserve scenario tests at each extraction boundary.

#### 2. Establish engineering quality gates

- Treat compiler warnings in first-party code as errors after resolving the
  intentional/third-party exceptions. Do not apply `-Werror` indiscriminately
  to generated GLAD/SDL code.
- Run Cppcheck in CI with a reviewed suppression file; resolve B-22’s
  shadowed `dt`, remove dead fields such as unused heartbeat state if truly
  unused, and normalize naming/const correctness where it improves clarity.
- Add AddressSanitizer/UndefinedBehaviorSanitizer desktop test configurations
  and use them for the scenario suite.
- Add formatting/lint policy and license/dependency notice review.

#### 3. Qualify the release candidate

- Build/test matrix: Linux, Windows, selected macOS policy from S1, Android.
- Require: normal build, static analysis, unit/scenario tests, shader checks,
  Android artifact verification and relevant device smoke report.
- Create a reproducible release checklist: version, changelog, controls,
  supported hardware/API, privacy/save location, known limitations, licenses,
  crash/log collection procedure and rollback plan.
- Run a focused external playtest on all nine days, all languages and each
  supported input type. Convert every reproducible issue into a tracked ID;
  do not hide known blockers in “caveats.”

### Test gate

- CI is green from a clean checkout on every claimed platform.
- Sanitizer scenario runs are clean on desktop.
- First-party static-analysis baseline contains no unreviewed high/medium
  correctness finding.
- Release candidate passes the nine-day playtest matrix and Android device
  matrix with attached evidence.

### Definition of Done

- [ ] B-19 through B-22 are closed or consciously documented as accepted
      non-blocking limitations.
- [ ] System boundaries let quest, environment, persistence and input tests
      run without OpenGL.
- [ ] A release cannot be tagged unless all required automated and manual
      gates have evidence.
- [ ] README/BUILDING/Android documentation match the shipped binaries.

### Deliverable

`patches/AURALITE_S8_release_hardening.patch`

---

# Whole-plan definition of done

- [ ] Every confirmed defect B-01 through B-22 is fixed, intentionally
      accepted with a documented rationale, or moved to a numbered follow-up
      with a reproduction test and a release impact classification.
- [ ] Risks B-23/B-24 have been tested on real Android hardware and are either
      closed or reflected in the supported-device policy.
- [ ] Desktop and Android builds are reproducible from a clean checkout with
      pinned/verified dependencies.
- [ ] Unit, scenario, localization, shader/FBO, static-analysis and platform
      build gates run in CI.
- [ ] The complete nine-day game loop, game-over/restart, save/load and
      touch-only Android path are validated.
- [ ] Player-facing documentation matches actual controls, platform support,
      settings, persistence and known limitations.

## Scope boundaries

This plan deliberately does **not** promise a new engine, multiplayer,
photorealistic rendering, external asset pipeline, ECS migration, controller
support, cloud saves or a full redesign of story/gameplay. Those can be
separate product phases after stability is established. The immediate goal is
that the existing game behaves correctly, fails clearly, builds reliably and
can be maintained without regressions.
