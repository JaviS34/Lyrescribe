# Lyrescribe

A JUCE (C++23) desktop app for musicians transcribing music by ear — load an audio file, play it back,
scrub, loop a region, and slow it down (or speed it up) without changing pitch. Inspired by the "Transcribe!" app.

## Build

```
cmake -S . -B build
cmake --build build
```

JUCE, Signalsmith Stretch and (on macOS) ONNX Runtime are fetched automatically via CPM on first
configure into `libs/` — no Projucer step needed. `-DLYRESCRIBE_BASIC_PITCH=OFF` skips ONNX Runtime
(the app then uses DSP note detection only). See `CLAUDE.md` for
architecture notes and AI-assistant guidance on this codebase.

## Features

### Implemented
- Audio file loading and playback (play / pause / stop). **Open** from the centred "Open File..." button in
  the empty waveform or **Cmd + O**; **Close File** (**Cmd + W**, File menu) fully releases the file and
  returns to the empty state, ready to open another. The open dialog accepts every format the app can decode
  (WAV, AIFF, FLAC, OGG, MP3, AAC/M4A, CAF, ... — on macOS via CoreAudio).
- **Open from YouTube** (File → Open from YouTube..., **Cmd + Shift + O**, or "From YouTube..." on the empty
  screen): paste a link (it's pre-filled from the clipboard), and the audio is downloaded with
  [yt-dlp](https://github.com/yt-dlp/yt-dlp) into a cache and opened like any other file. AAC (.m4a) is
  chosen, which macOS decodes directly, so ffmpeg isn't needed. Opening a link that's already cached is
  instant and works offline. Cache: `~/Library/Caches/Lyrescribe/YouTube/<video id>/<title>.m4a`
  ("Show cache" / "Clear cache" in the window).
  - **yt-dlp is managed by the app**, because YouTube changes often and a stale yt-dlp is the usual reason
    downloads stop working: on first use it downloads the official standalone release into
    `~/Library/Application Support/Lyrescribe/yt-dlp/`, then keeps it current with yt-dlp's own updater
    (`-U`). It checks before a download if the last check is over an hour old
    (`YTDLP_UPDATE_CHECK_HOURS` in `GLOBAL_CONSTANTS.h`; 0 = every time), and **whenever a download fails
    it updates and retries once automatically**. "Check for update" in the window does it by hand; the
    footer shows the installed version. To use another yt-dlp instead (e.g. Homebrew's), set the
    `LYRE_YTDLP` environment variable to its path; the app then leaves updating it to you.
  - YouTube currently needs a JavaScript runtime for yt-dlp; **deno** (`brew install deno`) is found in
    the usual install locations (Homebrew, `/usr/local/bin`, `~/.deno/bin`; node as a fallback) and passed
    to yt-dlp explicitly, since apps opened from the Finder don't get the shell's PATH. If it's missing
    and YouTube needs it, the error message says so.
  - For personal practice use; downloading may be against YouTube's terms of service.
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
- Keyboard playback control: space toggles playback; **arrow keys scrub**. A tap moves exactly one ruler
  tick at the current zoom, with a quick glide (~0.12 s) to it; tapping again responds immediately and
  stacks onto where the last tap was heading, so several fast taps move several ticks. Holding the key
  switches to continuous movement after a short pause, ramping up to 1.25 screens per second, scrolling
  the view to keep the playhead visible. Steps start from the position actually playing, and the
  transport jumps there when you let go. The timings live in `GLOBAL_CONSTANTS.h`
  (`SCRUB_STEP_ANIMATION_SECONDS`, `SCRUB_HOLD_DELAY_SECONDS`, `SCRUB_HOLD_SCREENS_PER_SECOND`,
  `SCRUB_HOLD_RAMP_SECONDS`).
- **Resizable panels:** drag the gap above the piano panel or above the bottom controls to make it
  taller or shorter (double-click the gap for the default size). The waveform gives up the space but
  never gets shorter than 120 px; sizes are clamped in `GLOBAL_CONSTANTS.h`.
- Playback controls: volume, and a choice of where playback starts from (beginning / current position / marker)

- **Piano keyboard with note detection** (toggle with the keyboard button in the bottom panel, **Cmd + K**,
  or View → Show Piano Keyboard). An 88-key keyboard under the waveform lights up the notes sounding at
  the playhead (playing or paused), fading in and out in a saturated version of the waveform colour (a
  detected note always lights at least 65 %; confidence adds the rest); a thin **light strip** above the
  keys glows where the audio matches notes strongly and stays dark where nothing matches. A small tick on
  lit keys shows whether the note is sharp or flat (±50 cents).
  - **Neural detection (AI pill in the panel, or Settings → Neural Note Detection):** on load, Spotify's
    [Basic Pitch](https://github.com/spotify/basic-pitch) model (Apache-2.0, bundled, 230 KB) transcribes
    the whole file in the background via [ONNX Runtime](https://onnxruntime.ai) (MIT; ~3 s for a 4-minute
    song, constant memory). The pill shows progress; once done the keys and strip come from the neural
    network, which is far more certain on real mixes (on the synthetic test set: every note found, no
    false notes at its 0.5 threshold, vs 82 % precision for the DSP detector). Click the pill to compare
    with DSP. Neural is macOS Apple Silicon only for now (ONNX Runtime is downloaded at configure time);
    elsewhere the pill says "AI n/a" and DSP is used. ONNX Runtime's telemetry is switched off.
  - **DSP detection** (instant fallback, and used while the neural pass runs): FFT → spectral whitening →
    harmonic-sum salience with iterative cancellation (Klapuri 2006) → octave and ghost checks.
  - **Spectrum** button: adds a spectrum line above the strip (the panel grows to make room). Like
    Transcribe!'s, it's linear and normalised to the loudest peak, so played notes are sharp spikes; while
    paused it uses a 4× longer window (~0.75 s) for extra-sharp peaks. (Detection keeps its own window:
    longer windows tested worse for detection.)
  - **"Listen for" presets** (Full Mix, Piano, Guitar, Bass, Voice / Choir) tune the DSP detector's range,
    harmonics, polyphony and window for the material. The **…** button next to the preset / Settings → Note Detection Settings...
    exposes every parameter live for experimenting (any change switches the preset to Custom), plus the
    neural note threshold.
  - **Zoom:** the keyboard opens at a comfortable key width (`PIANO_DEFAULT_WHITE_KEY_WIDTH` in
    `GLOBAL_CONSTANTS.h`, 26 px: about 4–5 octaves centred on middle C in a normal window; a wide window
    shows all 88 keys). **Cmd + scroll** or **pinch** zooms around the mouse (down to ~1.5 octaves), plain
    scrolling or the thin scroll bar under the keys pans. When detected notes are scrolled out of view,
    that edge of the keyboard glows.
  - **Labels:** every C carries its octave name (middle C bold), sized to the key; hovering any key shows
    its name in a dark pill near the bottom of the key, readable on white, black and lit keys.
  - **Press a key** to hear a pure sine (clickless attack/release) at the **Tone volume** set in the panel,
    for as long as the mouse button is held; drag across the keys to glide from note to note.
  - **Staff** button (or View → Show Staff Notation): a grand staff (treble + bass clef) at the right of
    the panel shows the notes currently lit on the keys as a chord of whole notes; the keyboard narrows to
    make room. Like the keys it follows the playhead (it shows what sounds *now*, not rhythm). Each note's
    **opacity is the detector's confidence**: solid when certain, faint when unsure, fading in and out with
    the keys. Black keys are spelled as sharps; C4 and up go on the treble staff; notes far above or below
    are written an octave closer with an 8va / 8vb mark.
  - **No clipping:** a transparent lookahead peak limiter on the final output guarantees the sum of music
    and tone stays under −0.5 dBFS (an amber dot by the volume slider shows when it's working), and the
    music is **ducked** by 10 dB while a tone sounds. Both are toggles in the Settings menu. The volume
    slider keeps its 0–200 % range and −6 dB headroom; above 100 % the limiter catches peaks.
- **Playback speed** (Speed slider under Volume in the bottom panel): 25–200 %, pitch preserved. 100 % sits
  in the middle of the slider, drags snap to 50/75/100/125/150 %, double-click returns to 100 %, and the
  value can be typed. Uses [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch)
  (MIT), a spectral time-stretcher that holds up well from about 50 % to 150 %; below ~50 % any stretcher
  smears transients. At exactly 100 % it is bypassed (bit-identical audio, no latency). The playhead,
  looping, seeking and note detection all follow the *audible* position, compensating for the stretcher's
  ~0.1–0.25 s internal latency, so loops end where you hear them end at any speed. Moving the slider off
  or back to 100 %, seeking and loop wraps while slowed down all crossfade over one audio block, so they
  don't click.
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

### Future
- **Neural detection follow-ups** — Windows/Linux/Intel builds (add those ONNX Runtime packages in
  `CMakeLists.txt`), caching the result per file, and using Basic Pitch's onset output for note starts.
- **Faster waveform redraw** — the waveform repaints fully at 120 Hz while playing, and macOS merges all
  dirty areas into one box, so that cost dominates CPU (see CLAUDE.md). Caching the waveform as an image
  and drawing only the playhead over it would cut it substantially.
- **Speed follow-ups** — transpose (Signalsmith already supports pitch shift, so a semitone/cents control is
  cheap), a fine-tune A=440 offset, and optionally a Rubber Band R3 engine (GPL or paid licence; best quality
  at extreme slow-downs).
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
