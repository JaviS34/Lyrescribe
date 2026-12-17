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

`MainComponent` (`Lyrescribe/Include/Lyrescribe/App/MainComponent.h`) is the root object and wires everything
together in its member-initializer list. Member declaration order is load-bearing and commented in the header:
`AudioFormatManager` → `WaveformPeaks` → `ApplicationCommandManager` → `AppState` →
`AudioEngine` (takes peaks + format manager; starts the peak build on load) → `AppController` (takes `AppState&`, `AudioEngine&`, command
manager) → `PlaybackControls` / `WaveformDisplay` (take `AppState&` + `AppController&`) → `MenuComponent` →
`TopBar`. Don't reorder these members without checking what each constructor reads from the previous ones.

The data/control flow is a mediator pattern:
- **`AppState`** (`State/AppState.h`) owns app state (loaded file info, theme) in a `juce::ValueTree`,
  broadcasting change notifications via the tree's listener mechanism. `ThemeSettings` (`State/ThemeSettings.h`)
  is a nested `ValueTree`-backed sub-object reached via `AppState::getThemeSettings()`.
- **`AudioEngine`** (`Audio/AudioEngine.h`) wraps a `juce::AudioTransportSource`/`AudioFormatReaderSource` pair
  and is the only thing that mutates playback. It does not know about `AppState`; it broadcasts changes itself.
- **`AppController`** (`Playback/AppController.h`) is the only component UI widgets talk to. It receives user
  intent calls (`playBtnPressed()`, `loadFile()`, `setLoopingFlag()`, `begin/update/endMouseScrub()`, etc.),
  translates them into `AudioEngine`/`AppState` calls, and is itself a `ChangeBroadcaster` that
  `MainComponent`/`WaveformDisplay`/`PlaybackControls` listen to. UI components should not drive `AudioEngine`
  directly — go through `AppController`.

**Known inconsistency, not yet resolved:** some state (file info, theme) lives in the `ValueTree`-backed
`AppState`, while other state of the same kind (loop start/end, looping flag, playhead mode, keyboard-scrub
flags) lives as plain member fields directly on `AppController`. This is a known architecture migration in
progress, not necessarily a bug to silently "fix". If you touch state ownership, call out the choice rather
than quietly picking a side.

### Theming

Colors come from `ThemeSettings` (name, primary/secondary/background/accent/text/waveform/playhead/playback
background), editable at runtime via the "Theme Picker" window and switched via `AppController::setDarkTheme()`
/ `setLightTheme()`. `GLOBAL_CONSTANTS.h` (`LyreGlobals::`) now holds only sizes/durations, not colors — new
themed UI should read from `ThemeSettings` so it reacts to theme changes. Each component holds its own
`ThemeSettings` copy and sets its own `onChange` (copies re-register as tree listeners; `onChange` isn't copied).
Some paint code still hardcodes colors (e.g. the `juce::Colours::black` borders).

### Timeline (waveform + ruler) and zoom

`WaveformDisplay` owns the visible time range (`setVisibleRange()`, reset to the whole file on load; it enforces
the file bounds and the zoom limit) and pushes it to `RulerComponent` and `WaveformOverview` (the bottom
overview/scrollbar strip, which requests changes via `onVisibleRangeRequested`). Zoom/scroll entry points:
`zoomBy()`, `zoomToFit()`, `scrollBy()`, wheel/pinch handlers, and the View-menu commands in `MainComponent`.

Follow mode (`FollowMode` page/continuous/off) is a user setting stored in `AppState` (ValueTree) and reached
through `AppController::get/setFollowMode()`; `WaveformDisplay::followPlayhead()` applies it each frame while
playing, and manual scrolling (wheel pan, dragging the overview window) sets it to `off`.

Closing a file: `AppController::closeFile()` → `AudioEngine::unloadFile()` (stop → `transportSource.setSource
(nullptr)` → destroy the reader source, which closes the file → clear `WaveformPeaks`) → reset `AppState` and
controller state. Keep that order; destroying the reader source before detaching it leaves the audio thread
with a dangling pointer.

Frame clock: `WaveformDisplay` animates from a `juce::VBlankAttachment` (`onFrame()`), not a timer, so it
runs at the display's refresh rate (120 Hz on ProMotion) and skips repaints when nothing visible changed.
Each frame calls `AppController::updateVisualPlayhead(vblankTimestamp)`, which advances the on-screen playhead
by the frame period and nudges it toward `AudioEngine::getEstimatedPlaybackPositionSeconds()` (the position
the audio thread publishes once per buffer, lock-free, extrapolated to "now"); big differences (seek, loop
wrap) snap. Loop logic must keep using the real engine position, not the visual one.

Waveform data comes from `Audio/WaveformPeaks` (replaced `juce::AudioThumbnail`): a min/max pyramid
(16 samples/bin, x4 per level) built on a background thread from its own reader and queried with
`getMinMax()`. Only fully built bins are read (atomic `baseBinsReady`), so drawing works while it loads.
`UI/WaveformRenderer.h` draws it, one column per physical pixel; both views use it. All time<->x conversion goes through `UI/TimeAxis.h` so the
waveform, playhead/markers, mouse mapping and ruler stay aligned; both components inset their plot area by
`LyreGlobals::WFM_PLOT_INSET_X`. Anything new drawn on the timeline (loop handles, zoom) should use the same
range + `TimeAxis` rather than its own math. Layout lives in `WaveformDisplay::resized()`, not `paint()`.
The ruler sits flush on the waveform: the ruler has a square, borderless bottom and the waveform's top border
is the divider; both use half-pixel-inset boxes so 1px borders are crisp. The overview strip joins the bottom
the same way (no gap, square waveform corners, overview box starts half a pixel above its top so it has no top
border; the waveform's bottom border is the divider). The three read as one panel.

Piano keyboard / notes: `Audio/NoteAnalyzer` (owned by `MainComponent` like `WaveformPeaks`, loaded/cleared
by `AppController::loadFile()/closeFile()`) analyses the window centred at a time on its own thread with its
own reader; `NoteAnalyzer::analyse()` is a pure function (testable offline). `UI/PianoPanel` (toggleable row
between waveform and controls; visibility is `AppState::pianoVisible`) holds `UI/PianoKeyboard`, which requests
analysis at the visual playhead each vblank and eases keys toward the result. Click-to-hear goes
`PianoKeyboard` → `AppController::previewNoteOn/Off` → `AudioEngine` → `Audio/PreviewSynth`
(`MidiKeyboardState` → `juce::Synthesiser` sine voices). The engine's output stage after the transport is:
ducking → + preview tone → `Audio/PeakLimiter` (always in the path; disabled = pure delay so toggling can't
jump). Don't use `juce::dsp::Limiter` there - it adds fixed make-up gain. The piano/preview/ducking/limiter/
preset settings live in the `AppState` ValueTree; the detection parameters themselves live in `NoteAnalyzer`
(not persisted; edited via `App/NoteDetectionWindow`).

Neural note detection: `Audio/BasicPitch` runs Spotify's Basic Pitch ONNX model (embedded via BinaryData
from `models/basic-pitch/nmp.onnx`) through ONNX Runtime's C API. ORT is **not linked**: it's downloaded by
CPM (macOS arm64 only), copied into `Contents/Frameworks` post-build, and `dlopen`ed at runtime
(`LYRESCRIBE_ORT_LIBRARY_NAME`); without it `BasicPitch.cpp` compiles to a stub that reports
`unavailable`. `NoteAnalyzer` owns the `BasicPitch` and merges its activations into `getLatestFrame()` at the
last requested time (keys + strip neural, spectrum and cents stay DSP). The pass streams the file (constant
memory) and follows `basic_pitch/inference.py`'s windowing exactly; frame times use the per-window formula in
`frameToSeconds()` (Basic Pitch's own frames->time mapping drifts). Telemetry is disabled after `CreateEnv`.

Repaint cost on macOS: without `JUCE_COREGRAPHICS_RENDER_WITH_MULTIPLE_PAINT_CALLS`, AppKit hands JUCE one
bounding box of all dirty areas, so while the waveform repaints each frame, the piano's partial repaints
merge into a near-full-window repaint. Enabling that flag (JUCE's Metal-layer path) was measured *worse*
(~87 % vs ~42 % CPU) because it uploads the whole window texture each frame; don't enable it. The piano
still repaints only changed keys/strip/spectrum and skips painting outside the clip, which pays off when
the waveform is idle (paused).

Playback speed: `Audio/TimeStretcher` (wraps Signalsmith Stretch, fetched by CPM into `libs/`) sits between
the transport and the output stage; at 1.0 it is a pure bypass. The transport position is where the
stretcher *reads*; what is heard lags by `TimeStretcher::getLatencySeconds()` of file time.
`AudioEngine::getPlaybackPositionSeconds()` therefore returns the *audible* position (read position minus
latency, or the pending target right after a seek), and every seek/start goes through
`setPlaybackPositionSeconds()`/`startPlayback()`, which call `requestRealign()` so the next output starts
exactly at that position. Anything that moves the transport must do the same. Every path switch (bypass <->
stretch, and re-aligns while stretching) renders the outgoing path for one more block into `fadeBuffer` and
crossfades into the new one; a hard switch clicks.
Real-time cost: leaving 100 % runs `outputSeek` (a burst of spectral frames) inside one callback.
`TimeStretcher.cpp` is therefore built with `-O2` even in Debug (`CMakeLists.txt`): at `-O0` that
burst took ~8 ms of a ~10 ms block and crackled under UI load. Keep heavy Signalsmith calls in that
file. `readSource()` reads in `maxBlock` pieces so the transport's resampler never reallocates on
the audio thread.

Keyboard scrub: `AppController::updateScrubKeys()` acts on key *transitions* (auto-repeat keyPressed calls
are ignored). A new press moves `scrubTargetPosition` by `scrubStepSeconds` (one visible ruler tick, pushed
each frame by `WaveformDisplay::onFrame()` via `setScrubScale()`); a held key moves the target continuously
after `SCRUB_HOLD_DELAY_SECONDS`. `updateVisualPlayhead()` eases the visual playhead toward the target
(`SCRUB_STEP_ANIMATION_SECONDS`). Release commits the *target* through `setPlayheadMode(FollowingTransport)`
and the playhead finishes its glide (`scrubSettleUntilSeconds`). Scrubbing starts from the engine's
position, not the smoothed visual one.

Keyboard zoom: `PianoKeyboard::layoutKeys()` lays all 88 keys out at `whiteKeyWidth` (auto default, or
`userWhiteKeyWidth` after Cmd+scroll / pinch) shifted by `firstWhite` (scroll, synced with its own
`juce::ScrollBar`); keys off-screen still have bounds but are clipped/skipped, and the strip only uses
visible keys. Anything drawn per key must tolerate keys outside `keysArea`.

Panel sizes: the piano panel and bottom controls heights are user-resizable (`UI/PanelResizeHandle` in the
gaps above them, handled in `MainComponent::setUpResizeHandles()`), stored in `AppState`
(`pianoPanelHeight`, `controlsHeight`) and shrunk in `MainComponent::resized()` when the window can't also
fit `WAVEFORM_MIN_HEIGHT`. Staff notation: `UI/StaffView` (inside `PianoPanel`, right side, visibility
`AppState::staffVisible`) draws the keys' current notes; it reads `PianoKeyboard::getNoteConfidence()` and
repaints from the keyboard's `onFrameUpdated` callback, so it has no clock of its own. `updateVisualPlayhead()` scales
its wall-clock step by the speed. Speed lives in `AppState` (`playbackSpeed`).

Loop region: a region always exists while a file is loaded (`AppController::resetLoopRegion()` on load). The
ruler handles loop interaction (see `RulerComponent`'s class comment for the gesture map: plain click seeks,
drag inside moves, handles resize, Cmd-gestures redefine) via `setLoopRegion()` / `moveLoopRegion()`; ruler
gestures never toggle looping. Colours come from `ThemeSettings::getLoopColour(isLooping)` (accent vs grey).
Loop state still lives as plain fields on `AppController` (see the known inconsistency above). The Loop
button mirrors `getLoopingFlag()` via PlaybackControls' timer, so code may change the flag directly.

YouTube import: `Util/YouTubeImporter` (owned by `MainComponent`, like `NoteAnalyzer`; must outlive
`App/YouTubeImportWindow`) runs yt-dlp via `juce::ChildProcess` on its own thread and hands the cached
file to `AppController::loadFile(const File&)`, so nothing downstream knows the source. yt-dlp is the
app-managed official binary (downloaded on first use, self-updated with `-U`: when the last check is
older than `YTDLP_UPDATE_CHECK_HOURS`, and update-and-retry-once after any failed download);
`LYRE_YTDLP` overrides it (e.g. a test stub that prints yt-dlp's `[lyre]` progress and `[lyre-file]`
lines). `ChildProcess::readProcessOutput` is a blocking `fread` of the full request, so output is read a
byte at a time to get live progress; `cancel()` kills the child to unblock the read.

### File organization

Headers live in `Lyrescribe/Include/Lyrescribe/<Layer>/` and implementations in `Lyrescribe/Source/<Layer>/`,
with layers `App/` (entry point, `MainComponent`, `TopBar`, theme editor), `Audio/`, `Playback/`
(`AppController`), `State/`, `UI/` (`PlaybackControls`, `WaveformDisplay`, `RulerComponent`, `MenuComponent`),
`Util/` (`TimeFormat`), `Platform/`, `Debug/`. Includes are written relative to `Include/Lyrescribe/`
(e.g. `#include "State/AppState.h"`). Small header-only classes (`TopBar`, `ThemeEditor*`, `RulerComponent`)
have no `.cpp`. New files must be added to `SourceFiles` in `CMakeLists.txt`.

### Platform-specific code

`Platform/Haptics.h` declares `Haptics::tick()`; `CMakeLists.txt` conditionally compiles
`Lyrescribe/Source/Platform/Haptics_mac.mm` on Apple and `Haptics_stub.cpp` (no-op) everywhere else — add new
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
