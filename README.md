# Lyrescribe

A JUCE (C++23) desktop app for musicians transcribing music by ear — load an audio file, play it back,
scrub, loop a region, and (soon) slow it down without distorting pitch. Inspired by the "Transcribe!" app.

## Build

```
cmake -S . -B build
cmake --build build
```

JUCE is fetched automatically via CPM on first configure — no Projucer step needed. See `CLAUDE.md` for
architecture notes and AI-assistant guidance on this codebase.

## Features

### Implemented
- Audio file loading and playback (play / pause / stop). **Open** from the centred "Open File..." button in
  the empty waveform or **Cmd + O**; **Close File** (**Cmd + W**, File menu) fully releases the file and
  returns to the empty state, ready to open another. The open dialog accepts every format the app can decode
  (WAV, AIFF, FLAC, OGG, MP3, AAC/M4A, CAF, ... — on macOS via CoreAudio).
- Waveform display with click/drag scrubbing; each channel of a stereo file is drawn in its own lane
- **Zoom & scroll** — Cmd + scroll wheel or trackpad pinch zooms around the mouse; plain scroll / two-finger
  swipe pans; **Cmd + =**, **Cmd + -**, **Cmd + 0** zoom in, out and to fit (also in the new **View** menu).
  The view can follow playback in three modes (View menu): **Page** (default — flip to the next page when
  the playhead leaves the view), **Cursor** (keep the playhead centred and scroll with it, except at the
  start/end of the file) and **Off**. Scrolling manually switches to Off. The small **Follow** button at the
  top toggles Cursor mode on/off. (Planned to move into a settings screen.) The ruler, playhead, loop
  handles and mouse mapping all follow the zoom.
- **Smooth, display-synced animation** — the waveform view redraws on every display refresh (120 Hz on
  ProMotion / high-refresh screens, 60 Hz elsewhere) instead of on a fixed timer, and the playhead glides at
  an even speed between audio buffers. Nothing is redrawn while idle.
- **Overview / scrollbar strip** under the waveform (Transcribe!-style; trial feature): shows the whole file
  with the loop region, playhead and last-clicked marker, and highlights the visible window. Ruler, waveform and
  strip are joined into one panel. Drag the window to scroll, drag its
  edges to zoom, click elsewhere to jump the view there, double-click to show the whole file.
- **Accurate waveform drawing** — waveform peaks are computed in the background at several resolutions
  (finest: one min/max per 16 samples, ~0.36 ms at 44.1 kHz), so detail holds up when zoomed in. Zoom stops
  at 16 samples per pixel (roughly 0.3–0.6 s across the view, depending on window width). ~17 MB of peak
  data for a 5-minute stereo file.
- **Seconds ruler** above the waveform, aligned with it: labelled major ticks (`m:ss`, `h:mm:ss` past an
  hour, decimals when zoomed in) plus minor ticks, automatically spaced so labels never crowd. The ruler and
  waveform form one panel (rounded outer corners, square shared edge).
- **Loop region on the ruler** — a loop region always exists once a file is loaded (defaults to the first
  10 s) and its handles are always visible: drawn in the accent colour while looping is on, greyed out while
  it's off. The Loop button is the only thing that turns looping on/off. Ruler mouse controls:
  - click / drag outside the region: does nothing (seek on the waveform instead)
  - drag inside the region: move the whole region (a click without dragging seeks there)
  - drag a handle: resize that edge (dragging past the other edge swaps them)
  - **Cmd + drag**: draw a new loop region
  - **Cmd + click** / **Cmd + Shift + click**: set the loop start / loop end at that point
- Keyboard playback control (space to toggle playback, arrow keys to scrub/seek)
- Playback controls: volume, and a choice of where playback starts from (beginning / current position / marker)

- **Piano keyboard with note detection** (toggle with the keyboard button in the bottom panel, **Cmd + K**,
  or View → Show Piano Keyboard). An 88-key keyboard under the waveform lights up the notes sounding at
  the playhead (playing or paused), fading in and out; a thin **light strip** above the keys glows where
  the audio matches notes strongly and stays dark where nothing matches. A small tick on lit keys shows
  whether the note is sharp or flat (±50 cents). Detection is DSP, not machine learning: FFT → spectral
  whitening → harmonic-sum salience with iterative cancellation (Klapuri 2006) → octave and ghost checks.
  - **"Listen for" presets** (Full Mix, Piano, Guitar, Bass, Voice / Choir) tune the range, harmonics,
    polyphony and window for the material. **Tune...** / Settings → Note Detection Settings... exposes every
    parameter live for experimenting (any change switches the preset to Custom); it can also swap the strip
    for a spectrum line.
  - **Click or drag across keys** to hear a pure sine (clickless attack/release) at the **Tone volume** set
    in the panel.
  - **No clipping:** a transparent lookahead peak limiter on the final output guarantees the sum of music
    and tone stays under −0.5 dBFS (an amber dot by the volume slider shows when it's working), and the
    music is **ducked** by 10 dB while a tone sounds. Both are toggles in the Settings menu. The volume
    slider keeps its 0–200 % range and −6 dB headroom; above 100 % the limiter catches peaks.
### In progress
- **Theming** — light/dark themes and a runtime theme editor exist but don't behave the way intended yet;
  open to redesigning this from scratch. (Fixed: components never received theme-change notifications
  because their copies of `ThemeSettings` didn't register as listeners.)
- **Timeline ruler** — the seconds ruler is done (see above). Still planned: a second ruler marked in bars.
  Each ruler should be independently toggleable, with both able to be shown at once, though one must always
  be active.
- **Looping** — region editing and playback looping work (see above). Not yet: keyboard shortcuts for
  setting loop in/out points at the playhead, and deciding whether Play should jump into the loop when the
  playhead is outside it (today playback only loops once it passes through the region). Open question:
  whether dragging a handle should also require a modifier.
- **Menu bar items** — File (Open/Close), View (zoom, follow mode) and Settings (light/dark theme, Theme
  Picker) work. The top-bar theme buttons were removed in favour of the menu. Not yet in menus: playback and
  looping controls; the Edit menu is a placeholder.

### Planned next — flagship feature
- **Variable-speed playback**, primarily slowing audio down without distorting pitch (time-stretching).
  This is meant to be the app's core selling point, the way it is for "Transcribe!". Needs research into
  the right approach before implementation.

### Future
- **Neural note detection** — an offline, whole-file pass with Spotify's Basic Pitch (Apache-2.0; already
  ported to C++ in the NeuralNote JUCE plugin via RTNeural + ONNX Runtime) for much better accuracy on
  dense mixes, feeding the same keyboard. The current DSP detector stays as the instant, real-time view.
- **Piano roll** — whole-song note view (Transcribe! opens one in a separate window); a possibility.
- **Settings screen** — home for preferences such as the follow mode (currently in the View menu).
- **Sample-level zoom** — zooming past 16 samples per pixel would need raw sample reads for the visible
  window (a sample-accurate line instead of min/max columns). Not needed for transcription so far.
- **Decide on the overview strip** — kept as a trial; may be removed or restyled.
- Revisit/redesign theming (see above)
- Mono channel splitting (mute left or right channel independently)
- Panning control
- Further out, once the UI/UX is more mature: AI-assisted stem separation (removing vocals or specific
  instruments) to make transcription easier
