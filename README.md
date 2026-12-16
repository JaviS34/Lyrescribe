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
- Waveform display with click/drag scrubbing
- Keyboard playback control (space to toggle playback, arrow keys to scrub/seek)
- Playback controls: volume, and a choice of where playback starts from (beginning / current position / marker)

### In progress
- **Theming** — light/dark themes and a runtime theme editor exist but don't behave the way intended yet;
  open to redesigning this from scratch.
- **Timeline ruler** — two ruler types are planned: one marked in seconds, one in bars. Each should be
  independently toggleable, with both able to be shown at once, though one must always be active. Not yet
  fully implemented.
- **Looping** — loop region state (start/end, on/off) already exists, but drag-to-select loop handles on
  the ruler are blocked on the ruler work above.
- **Menu bar items** — a menu component exists but isn't wired up yet to control playback, looping, or
  themes.

### Planned next — flagship feature
- **Variable-speed playback**, primarily slowing audio down without distorting pitch (time-stretching).
  This is meant to be the app's core selling point, the way it is for "Transcribe!". Needs research into
  the right approach before implementation.

### Future
- Revisit/redesign theming (see above)
- Mono channel splitting (mute left or right channel independently)
- Panning control
- Further out, once the UI/UX is more mature: AI-assisted stem separation (removing vocals or specific
  instruments) to make transcription easier
