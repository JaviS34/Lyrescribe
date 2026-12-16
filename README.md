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
- Audio file loading and playback (play / pause / stop)
- Waveform display with click/drag scrubbing; each channel of a stereo file is drawn in its own lane
- **Seconds ruler** above the waveform, aligned with it: labelled major ticks (`m:ss`, `h:mm:ss` past an
  hour, decimals when zoomed in) plus minor ticks, automatically spaced so labels never crowd. The ruler and
  waveform form one panel (rounded outer corners, square shared edge). Clicking the ruler seeks, like
  clicking the waveform.
- **Loop region on the ruler** — a loop region always exists once a file is loaded (defaults to the first
  10 s) and its handles are always visible: drawn in the accent colour while looping is on, greyed out while
  it's off. The Loop button is the only thing that turns looping on/off. Ruler mouse controls:
  - click / drag outside the region: seek / scrub, same as the waveform (keeps playing if playing)
  - drag inside the region: move the whole region (a click without dragging seeks there)
  - drag a handle: resize that edge (dragging past the other edge swaps them)
  - **Cmd + drag**: draw a new loop region
  - **Cmd + click** / **Cmd + Shift + click**: set the loop start / loop end at that point
- Keyboard playback control (space to toggle playback, arrow keys to scrub/seek)
- Playback controls: volume, and a choice of where playback starts from (beginning / current position / marker)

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
- **Menu bar items** — a menu component exists but isn't wired up yet to control playback, looping, or
  themes (e.g. the "Theme Picker" menu item is registered but does nothing yet).

### Planned next — flagship feature
- **Variable-speed playback**, primarily slowing audio down without distorting pitch (time-stretching).
  This is meant to be the app's core selling point, the way it is for "Transcribe!". Needs research into
  the right approach before implementation.

### Future
- **Waveform zoom / scroll** — the waveform and ruler already draw from a shared visible time range
  (`WaveformDisplay::setVisibleRange()`), so zoom only needs input handling (e.g. pinch / Cmd+scroll /
  +/- keys) and a horizontal scroll to drive it; the ruler rescales its ticks automatically.
- Revisit/redesign theming (see above)
- Mono channel splitting (mute left or right channel independently)
- Panning control
- Further out, once the UI/UX is more mature: AI-assisted stem separation (removing vocals or specific
  instruments) to make transcription easier
