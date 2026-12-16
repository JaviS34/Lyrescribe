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

	//Playhead===========================================================================
	static constexpr int PLAY_HEAD_THICKNESS = 3;

	//Playback Controls======================================================================
	constexpr int  TIME_LABEL_SIZE = 20;

	//Controls' values
	constexpr double SCRUB_DISCRETE_DURATION = 0.330;
}
