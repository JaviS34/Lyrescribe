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
	constexpr double SCRUB_DISCRETE_DURATION = 0.330;
	//Piano keyboard panel==============================================================
	static constexpr int PIANO_PANEL_HEIGHT = 118;
	static constexpr int PIANO_PANEL_GAP = 8;          // space between the waveform and the piano panel
	static constexpr int PIANO_GUTTER_WIDTH = 128;     // controls column at the panel's left
	static constexpr int PIANO_STRIP_HEIGHT = 8;       // the light strip above the keys
	static constexpr int PIANO_SPECTRUM_HEIGHT = 34;   // optional spectrum line above the strip (panel grows by this + 3)
	static constexpr int PIANO_STRIP_GAP = 5;          // between the strip and the keys
}
