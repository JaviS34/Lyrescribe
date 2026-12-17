//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Layout-only constants. Theme colors live in ThemeSettings (State/ThemeSettings.h)
// so the active theme can change them at runtime - don't add colors here.
namespace LyreGlobals {
	//Layout=============================================================================
	static constexpr float CORNER_ROUNDNESS = 8.0f;  // Slightly more rounded for modern look
	static constexpr float WFM_CORNER_ROUNDNESS = CORNER_ROUNDNESS;
	static constexpr unsigned int BORDER_THICKNESS = 1;

	// Horizontal padding between the waveform box edge and where the timeline starts/ends.
	// Shared by WaveformDisplay and RulerComponent so their time axes line up.
	static constexpr float WFM_PLOT_INSET_X = 4.0f;
	//Ruler==============================================================================
	static constexpr int RULER_HEIGHT = 26;
	static constexpr double RULER_MIN_LABEL_SPACING = 80.0; // px between labelled ticks
	static constexpr double RULER_MIN_TICK_SPACING = 5.0;   // px between minor ticks
	static constexpr int RULER_DRAG_THRESHOLD = 3;           // px of movement before a ruler click becomes a loop drag
	//Loop region========================================================================
	static constexpr float LOOP_HANDLE_HIT_WIDTH = 6.0f;     // px either side of a handle that grabs it
	static constexpr float LOOP_HANDLE_FLAG_SIZE = 7.0f;     // px size of the flag drawn atop each handle
	static constexpr double DEFAULT_LOOP_LENGTH = 10.0;      // seconds; region created on file load
	//Overview / zoom====================================================================
	static constexpr int OVERVIEW_HEIGHT = 20;
	static constexpr float OVERVIEW_EDGE_HIT_WIDTH = 5.0f;     // px either side of a window edge that grabs it
	static constexpr double MIN_VISIBLE_SECONDS = 0.05;        // floor on the zoom limit
	static constexpr double KEY_ZOOM_STEP = 2.0;               // Cmd+= / Cmd+- zoom factor
	static constexpr double WHEEL_ZOOM_SENSITIVITY = 4.0;      // Cmd+wheel: zoom factor 2^(-deltaY * this)
	static constexpr double WHEEL_SCROLL_SENSITIVITY = 0.5;    // wheel pan: fraction of the view per unit delta
	static constexpr double FOLLOW_PAGE_LEAD = 0.02;           // when paging, playhead lands this far into the view
	//Playhead===========================================================================
	static constexpr int PLAY_HEAD_THICKNESS = 3;

	//Playback Controls======================================================================
	constexpr int  TIME_LABEL_SIZE = 20;

	//Controls' values
	//YouTube import (yt-dlp)===========================================================
	// Before a download, yt-dlp's self-update runs if the last check is at least this old (0 = before
	// every download). A failed download also updates and retries once, whatever this says.
	static constexpr int YTDLP_UPDATE_CHECK_HOURS = 1;

	//Keyboard scrubbing (arrow keys)===================================================
	// A tap moves one ruler tick; the playhead glides there, settling in about this long. Taps in quick
	// succession stack onto the target, so each one responds immediately.
	static constexpr double SCRUB_STEP_ANIMATION_SECONDS = 0.12;
	// Holding a key: after this delay the playhead travels continuously...
	static constexpr double SCRUB_HOLD_DELAY_SECONDS = 0.22;
	// ...reaching this speed (in screen widths per second, so it suits any zoom)...
	static constexpr double SCRUB_HOLD_SCREENS_PER_SECOND = 1.25;
	// ...over this ramp, starting from roughly the tapping rate so there is no lurch.
	static constexpr double SCRUB_HOLD_RAMP_SECONDS = 0.25;

	//Piano keyboard panel==============================================================
	static constexpr int PIANO_PANEL_HEIGHT = 118;     // default; the panel is resizable (drag its top edge)
	static constexpr int PIANO_PANEL_MIN_HEIGHT = 104;
	static constexpr int PIANO_PANEL_MAX_HEIGHT = 420;
	static constexpr int CONTROLS_HEIGHT = 80;         // bottom panel default; resizable (drag its top edge)
	static constexpr int CONTROLS_MIN_HEIGHT = 64;
	static constexpr int CONTROLS_MAX_HEIGHT = 170;
	static constexpr int WAVEFORM_MIN_HEIGHT = 120;    // resizing panels never squeezes the waveform below this
	static constexpr int RESIZE_HANDLE_HEIGHT = 8;     // grab zone over the edge between panels
	static constexpr int STAFF_MIN_WIDTH = 150;        // staff notation beside the keyboard
	static constexpr int STAFF_MAX_WIDTH = 300;
	static constexpr int PIANO_PANEL_GAP = 8;          // space between the waveform and the piano panel
	static constexpr int PIANO_GUTTER_WIDTH = 128;     // controls column at the panel's left
	// Keyboard zoom: white-key width (px) it opens at, so a normal window shows ~4-5 octaves around
	// middle C and only a wide one shows all 88 keys. Cmd+scroll / pinch zooms, scroll pans.
	static constexpr float PIANO_DEFAULT_WHITE_KEY_WIDTH = 26.0f;
	static constexpr float PIANO_MIN_VISIBLE_WHITE_KEYS = 10.0f; // most zoomed in: ~1.5 octaves
	static constexpr int PIANO_SCROLLBAR_HEIGHT = 7;
	static constexpr int PIANO_STRIP_HEIGHT = 8;       // the light strip above the keys
	static constexpr int PIANO_SPECTRUM_HEIGHT = 34;   // optional spectrum line above the strip (panel grows by this + 3)
	static constexpr int PIANO_STRIP_GAP = 5;          // between the strip and the keys
}
