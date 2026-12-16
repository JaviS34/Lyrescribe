# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Lyrescribe is a JUCE desktop app (C++23) for musicians: load an audio file, play/pause/stop,
scrub the waveform, and (in progress) loop a region — similar in spirit to the "Transcribe!" app.
It targets Standalone + AU + VST3 build products but is not itself an audio plugin host or DSP project;
the plugin formats exist mainly so the same binary can be loaded inside a DAW.

## Build

JUCE is fetched automatically via CPM (CMake Package Manager) — there is no Projucer step and no
manual JUCE install required.

```
cmake -S . -B build
cmake --build build
```

- CMake >= 3.25 is required (3.22 is JUCE's own minimum, but this project's `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`
  usage needs 3.25).
- First configure will download JUCE 8.0.12 into `libs/juce` (pinned by `GIT_TAG` in `CMakeLists.txt` —
  do not bump this casually, see "Working with the JUCE API" below) and CPM itself into `build/cmake`.
- `libs/juce`, `build/`, `cmake-build-debug/`, and `Builds/` are all generated/vendored and gitignored —
  never hand-edit anything under `libs/juce`.
- There is no test suite and no lint/format command configured. `CMakeLists.txt` has commented-out
  scaffolding for `cmake/CompilerWarnings.cmake`, `cmake/Util.cmake`, and a `BUILD_TESTS` option with a
  GoogleTest-based `test/` subdirectory — none of this exists yet, it's aspirational.

## Working with the JUCE API

Past AI-assisted sessions on this project suggested JUCE functions/patterns that were outdated or no
longer the recommended approach for the pinned version. Because the exact JUCE version this project
builds against is vendored locally, **prefer grepping `libs/juce/modules` for the real header/signature
over recalling JUCE API from training data** before writing any non-trivial JUCE call (anything beyond
basic `Component`/`Graphics` usage) — module headers live at
`libs/juce/modules/<module_name>/<module_name>.h` with implementation split across subfolders (e.g.
`juce_gui_basics/buttons/`, `juce_audio_basics/sources/`). Treat that checkout as the ground truth for
"does this method/overload exist and what does it do in 8.0.12," not a prior conversation's assumption.

## Architecture

### Composition and initialization order

`MainComponent` (`Lyrescribe/Include/Lyrescribe/MainComponent.h`) is the root object and wires everything
together in its member-initializer list. The order is load-bearing and commented in the header as such:
`AppSettings` → `AudioEngine` (takes `AppSettings&`) → `AppController` (takes both) → `PlaybackControls` /
`WaveformDisplay` (take `AppSettings&` + `AppController&`) → `MenuComponent`. Don't reorder these members
without checking what each constructor reads from the previous ones.

The data/control flow is a mediator pattern:
- **`AppSettings`** owns persistent app state (loaded file info, theme) in a `juce::ValueTree`, broadcasting
  change notifications via the tree's listener mechanism. `ThemeSettings` is a nested `ValueTree`-backed
  sub-object reached via `AppSettings::getThemeSettings()`.
- **`AudioEngine`** wraps a `juce::AudioTransportSource`/`AudioFormatReaderSource` pair and is the only
  thing that mutates playback. It takes `AppSettings` by `const&` (read-only) and broadcasts changes itself.
- **`AppController`** is the only component UI widgets talk to. It receives user intent calls
  (`playBtnPressed()`, `loadFile()`, `setLoopingFlag()`, etc.), translates them into `AudioEngine`/`AppSettings`
  calls, and is itself a `ChangeBroadcaster` that `MainComponent`/`WaveformDisplay`/`PlaybackControls` listen to.
  UI components should not reach into `AudioEngine` or `AppSettings` directly — go through `AppController`.

**Known inconsistency, not yet resolved:** some state (file info, theme) lives in the `ValueTree`-backed
`AppSettings`, while other state of the same kind (loop start/end, looping flag, playback mode, keyboard-scrub
flags) lives as plain member fields directly on `AppController`. This is a known architecture migration in
progress, not necessarily a bug to silently "fix" — recent commits are deliberately moving state out of ad
hoc places and into `AppController`/`AppSettings`. If you touch state ownership, call out the choice rather
than quietly picking a side.

### Theming has two sources of truth

`Lyrescribe/Include/Lyrescribe/GLOBAL_CONSTANTS.h` defines static `LyreGlobals::...` colors, while
`ThemeSettings` (inside `AppSettings.h`) stores a separate, live-editable set of theme colors in the
`ValueTree` (name, primary/secondary/background/accent/text/waveform/playhead, editable at runtime via the
"Theme Picker" window in `MainComponent`). Most components should read colors from `ThemeSettings` so they
update when the user changes the theme; a few (e.g. `RulerComponent`) currently paint with `LyreGlobals`
constants directly and won't react to theme changes. Be aware of which one a component is using before
adding new themed UI.

### File organization convention (with two known exceptions)

Each class generally gets its own header in `Lyrescribe/Include/Lyrescribe/` and implementation in
`Lyrescribe/Source/`. Two files currently break this on purpose/by history and shouldn't be "fixed" as a
side effect of unrelated work:
- `MainComponent.h` also defines `TopBar`, `ThemeEditorComponent`, and `ThemeEditorWindow`.
- `WaveformDisplay.h` also defines `RulerComponent` (the ruler was recently moved to live alongside the
  waveform display — see git log).

`CustomLookAndFeel.h`/`.cpp` currently has its implementation fully commented out — the app runs with
JUCE's default `LookAndFeel`, nothing custom is actually wired in despite the file existing.

### Platform-specific code

`Haptics.h` declares `Haptics::tick()`; `CMakeLists.txt` conditionally compiles
`Lyrescribe/Source/Haptics_mac.mm` on Apple and `Haptics_stub.cpp` (no-op) everywhere else — add new
platform variants the same way rather than `#ifdef`-ing inside one file.

### Binary assets

SVG icons (play/pause/stop/speaker/loop button states) are compiled into a `LyrescribeBinaryData` library
via `juce_add_binary_data` in `CMakeLists.txt`, under the `Lyrescribe::BinaryData` namespace. New graphics
assets go in `graphics/` and must be added to the `SOURCES` list in `CMakeLists.txt`'s
`juce_add_binary_data` call to be picked up.

### Legacy files

`Lyrescribe.jucer` and `JuceLibraryCode/` are leftovers from before the project migrated to CMake/CPM.
They are not part of the current build (the CMake build doesn't reference them) and shouldn't be treated
as a source of truth for project configuration — `CMakeLists.txt` is authoritative.
