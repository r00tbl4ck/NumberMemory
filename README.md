# Number Memory

A psychological-horror memory game for desktop (Windows / Linux), built with **C++20 + SDL3**, targeting a future Steam release.

Two fully independent modes:

* **Basic Memory** – a clean, configurable number/character memory test.
* **SchizoMem** – an escalating, curse-ridden descent with health, hardcore mode, fifteen curses and hacking events.

---

## Requirements

| Dependency | Version | Notes |
|---|---|---|
| C++ compiler | C++20 (GCC 11+, Clang 14+, MSVC 2022) | |
| CMake | 3.24+ | |
| SDL3 | 3.2+ | window, renderer, input, audio, timing |
| SDL3_ttf | 3.2+ | text rendering |
| nlohmann/json | 3.11+ | used from the system if found, otherwise fetched automatically by CMake (v3.11.3, hash-pinned) |

### Linux (Arch)
```bash
sudo pacman -S cmake ninja sdl3 sdl3_ttf nlohmann-json
```
On Debian/Ubuntu, SDL3 may need to be built from source if your distro does not package it yet.

### Windows
Install the SDL3 and SDL3_ttf development packages (e.g. via vcpkg: `vcpkg install sdl3 sdl3-ttf nlohmann-json`) and pass the vcpkg toolchain file to CMake. The SDL DLLs are copied next to the executable after a build.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```
```bash
cmake --build build
```
```bash
./build/NumberMemory
```

Assets (`assets/`) are copied next to the executable at build time. `cmake --install build --prefix dist` produces a self-contained folder (executable + assets) suitable as a Steam depot.

Command line options: `--no-audio`, `--save-dir <dir>`, `--assets <dir>`.

## Tests

```bash
cmake --build build --target nm_tests
```
```bash
cd build && SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy ./nm_tests
```

`ctest` also works (it sets the environment automatically). Pass a substring to run a subset, e.g. `./nm_tests curse_`. The integration tests drive the **real game** (state machine, renderer, input events) offscreen with a manual clock and write screenshots to `build/screens/`.

Coverage (54 tests): deadline timer & pause/resume precision, sequence generation, every Basic Memory setting, streaks, save round-trip & crash recovery, SchizoMem length/curse progression, curse duration, permanent-curse probability (~25 % from level 30), stacking, health & hardcore, manual curses, hack penalty floor, every curse individually, all fifteen curses combined, the timer never freezing under any curse, hack pause / exact resume / failure, unstable input box hover-pause (exactly 1 s, no re-freeze while inside, re-trigger on re-entry), clicking the moving submit button, flying objects bouncing / never stationary, leaving and returning to modes, and save persistence between launches.

---

## Controls

| Key | Action |
|---|---|
| Type | Enter your answer |
| Enter | Submit / next round / "ready" during Basic memorization |
| Backspace | Delete (disabled by Blindfolded Typing) |
| Esc | Pause menu (timers freeze, remaining time preserved) |
| F11 | Toggle fullscreen |
| Arrow keys + Enter | Navigate the main menu |

Losing window focus automatically pauses a round.

## Game modes

### Basic Memory
Show sequence → memorize (countdown) → type it → result → next round. Settings (saved per player):
fixed or **random length range**, fixed or **random memorization-time range**, numbers / letters / special characters / uppercase / lowercase, case-sensitive checking, auto-start next round, and progressive difficulty (+1 length every 3 streak, −3 % time per streak). Current and best streak are tracked.

### SchizoMem
* Starts at 4 digits; +1 base length every 15 successful levels.
* After level 10, and every 10 successful levels after that, a new random curse (never a duplicate of an active one) arrives and lasts 10 levels.
* From level 30, a newly unlocked curse has a 25 % chance to be **permanent**. Curses stack.
* 3 health (wrong answer −1). **Hardcore**: one mistake ends the run.
* Before a run you can hand-pick any curses; they are active from level 1 for the whole run.
* Active curses, health, level, streak, memorization time and firewall (hack) status are always on screen.

#### Curses
| Curse | Effect |
|---|---|
| Letters | Letters appear in the sequence |
| Special Characters | Symbols such as `# % & ?` appear |
| Case Sensitive | Mixed-case letters, case must match |
| Reverse Input | Enter the sequence backwards |
| Extra Digit | +2 extra digits per sequence |
| Upside Down | Sequence rotated 180°, flipped or mirrored (+ wobble) |
| Memory Leak | While typing, characters get hidden or erased |
| Phantom Echo | Ghost of the previous sequence (or a decoy) lingers |
| Corrupted Input | Digit keys are pairwise swapped; the keymap is shown |
| Blindfolded Typing | Input masked, backspace disabled |
| Phantom Cursors | Fake cursors roam; some mirror your hand |
| Shattered Screen | Cracks, shards, glitch bursts; more cracks on damage |
| Flying Distractions | Erratic bouncing objects with random accel / turns / speed bands |
| Unstable Interface | The answer box flees across the screen. Mouse entry freezes it for exactly 1 s (re-entry re-triggers); damage shatters it and makes it faster and more aggressive |
| System Intrusion | Fake hacks interrupt memorization |

#### Hacking events
When triggered during memorization the round countdown is **paused immediately** and its exact remaining time stored. A separate intrusion screen asks for an override code within a time limit.
* Success: the round resumes with the exact remaining time; future memorization times shrink by 0.2 s per defense (floor 0.5 s); a reward opportunity is banked.
* Failure: −1 health (game over if that was the last), then the round resumes.

**Rewards:** the reward architecture (`RewardManager`, a pool of five positive effects, `RewardSelectionState`) is implemented and earning works, but choosing / applying rewards is intentionally disabled (`RewardManager::kSelectionEnabled = false`) until a future update.

---

## Architecture

```
src/
  core/      Game loop, StateMachine, GameState, TimerManager (Countdown), TimeSource,
             InputManager, Config (JSON tunables), Rng, Types
  gfx/       UIManager (fonts, text cache, primitives), Widgets, RAII SDL handles
  audio/     AudioManager – procedurally synthesised SFX + ambience, SDL3 audio streams
  save/      SaveData (JSON mapping), SaveManager (atomic writes + .bak fallback)
  logic/     SequenceGenerator, AnswerField
  modes/basic/   BasicMemorySession  (pure rules, no SchizoMem dependency)
  modes/schizo/  SchizoSession, ProgressionManager
  curses/    Curse base + CurseContext, CurseManager, CurseRegistry, impl/<one file per curse>
  hack/      HackEvent
  rewards/   RewardManager
  states/    MainMenu, Settings, Statistics, BasicSetup, BasicPlay, SchizoSetup,
             SchizoPlay, HackState, RewardSelection, Pause, GameOver
```

Key design decisions:
* **Timer:** `Countdown` is deadline-based on the SDL performance counter: remaining = deadline − now, computed every frame. Pausing stores the exact remainder; resuming sets a new deadline. Expiry is polled (`consumeExpiry()` fires once), so there are no callbacks to duplicate. `TimerManager` maps one key to one countdown, and each gameplay state owns one key that it releases on exit.
* **Curses can't touch the timer.** They only see `CurseContext` (sequence, answer field, input box, mouse, render style, hack request flag). The play state handles hack requests.
* **State stack:** overlays (hack, pause, rewards) are pushed. The state below gets `onPause` / `onResume`, which pauses and resumes its countdown. Transitions are deferred to frame boundaries, and only the top state gets events, so no stale handlers survive.
* **Mode independence:** Basic Memory code (`BasicMemorySession`, `BasicSetupState`, `BasicPlayState`) has no dependency on SchizoMem or curses.
* **Rendering:** each frame renders to a 1280×720 target texture, then a post-process pass applies chromatic split, slice glitch, shake and red flash, and the result is letterboxed to the window.
* **Data-driven tuning:** `assets/config/game_config.json` controls the progression, hack and timing numbers.

### Adding a curse
1. Add an id to `CurseId` (`curses/Curse.h`).
2. Declare the class in `curses/Curses.h`, implement it in `curses/impl/`.
3. Register name, key and factory in `curses/CurseRegistry.cpp`.
It then automatically appears in the selection menu, the random pool, the HUD and the tests that iterate all curses.

## Save data
Saved as JSON at the platform user-data path (`SDL_GetPrefPath`):
* Linux: `~/.local/share/NumberMemory/NumberMemory/save.json`
* Windows: `%APPDATA%\NumberMemory\NumberMemory\save.json`

Contents: settings, Basic Memory settings, selected curses / hardcore, Basic stats (games, rounds, correct, best streak, longest sequence), SchizoMem stats (runs, highest level, total successful levels, best streak, hardcore runs/record, hacks defended/failed, health lost, rewards).
Writes go to `save.json.tmp`, get flushed, and are renamed over the old save; the previous save is kept as `save.json.bak`. A corrupt save is moved to `save.json.corrupt` and the backup is loaded.

## Assets & licensing
* Fonts: Noto Sans / Noto Sans Mono, SIL Open Font License 1.1 (`assets/fonts/OFL.txt`).
* Audio: all sound effects and the ambience drone are synthesised in code at startup. No third-party audio is used.

## Known limitations / next steps
* Positive rewards are deliberately disabled (architecture only, as specified).
* Steamworks (achievements, cloud saves) is not integrated yet. `SaveManager` is the place to hook Steam Cloud.
* The rendered game was tested on Linux (Wayland). The Windows build is set up in CMake but not compiled in this environment.
