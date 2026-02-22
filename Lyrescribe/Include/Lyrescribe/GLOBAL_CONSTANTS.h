//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace LyreGlobals {
	//Layout=============================================================================
	static constexpr float CORNER_ROUNDNESS = 8.0f;  // Slightly more rounded for modern look
	static constexpr float WFM_CORNER_ROUNDNESS = CORNER_ROUNDNESS;
	static constexpr unsigned int BORDER_THICKNESS = 1;
	static constexpr unsigned int BORDER_DIST_X = 2;
	static constexpr unsigned int BORDER_DIST_Y = 5;

	//Controls===========================================================================
	const juce::Colour SLIDERKNOB_COLOR = juce::Colour::fromString("0xff6366f1"); // Modern indigo
	const juce::Colour BUTTON_COLOR = juce::Colour::fromString("0xff2d2d2d"); // Dark gray

	//Main application background========================================================
	const juce::Colour MAIN_COMP_BCK_COLOR = juce::Colour::fromString("0xff1a1a1a"); // Deep dark gray

	//Waveform background================================================================
	const std::string WFM_BCK_COLOR_STR = "0xff0f0f0f"; // Near black
	const juce::Colour WFM_BCK_COLOR = juce::Colour::fromString(WFM_BCK_COLOR_STR);

	//NICE BLUE
	const std::string WFM_COLOR_STR = "0xff0085b2";
	// const juce::Colour WFM_COLOR                      = juce::Colour::fromString(WFM_COLOR_STR);

	// const std::string WFM_COLOR_STR                   = "0xffb14c00";
	// const std::string WFM_COLOR_STR                   = "0xff0045b1";

	// const juce::Colour WFM_COLOR                      = juce::Colour::fromString(WFM_COLOR_STR);

	// OPTION 6: Teal (balanced, professional) LIKE
	//const std::string WFM_COLOR_STR                   = "0xff14b8a6";
	const juce::Colour WFM_COLOR = juce::Colour::fromString(WFM_COLOR_STR);

	//Font Color=========================================================================
	const juce::Colour GENERAL_FONT_COLOR = juce::Colour::fromString("0xffffffff"); // Light gray

	//Playhead===========================================================================
	const std::string PLAY_HEAD_COLOR_STR = "0xfffbbf24"; // Amber/gold for visibility
	const juce::Colour PLAY_HEAD_COLOR = juce::Colour::fromString(PLAY_HEAD_COLOR_STR);
	static constexpr int PLAY_HEAD_THICKNESS = 3;


	//Playback Controls======================================================================
	const std::string PLAYBACK_CTRLS_BKG_COLOR_STR = "0xff262626"; // Slightly lighter than main bg
	const juce::Colour PLAYBACK_CTRLS_BKG_COLOR = juce::Colour::fromString(PLAYBACK_CTRLS_BKG_COLOR_STR);
	const juce::Colour TIME_LABEL_COLOR_SCRUB = juce::Colour::fromString("0xff60a5fa"); // Blue for scrubbing
	const juce::Colour TIME_LABEL_COLOR_EDITING = juce::Colour::fromString("0xfff87171"); // Coral red for editing
	const juce::Colour TIME_LABEL_COLOR = juce::Colour::fromString("0xffa3a3a3"); // Light gray default

	constexpr int  TIME_LABEL_SIZE = 20;
	constexpr int  TIME_LABEL_EDITING = TIME_LABEL_SIZE + 3;


	//Controls' values
	constexpr double SCRUB_DISCRETE_DURATION = 0.330;


}

struct Theme
{
	juce::String name;

	juce::Colour primary;
	juce::Colour secondary;
	juce::Colour background;
	juce::Colour accent;
	juce::Colour text;
	juce::Colour playbackBackground;
	juce::Colour waveformBackground;
	juce::Colour waveformColor;
	// ... all your colours and maybe font sizes

	// Serialise to/from JSON for saving
	[[nodiscard]] juce::var toVar() const
	{
		auto* obj = new juce::DynamicObject();
		obj->setProperty("name", name);
		obj->setProperty("background", background.toString());
		obj->setProperty("accent", accent.toString());
		// etc.
		return juce::var(obj);
	}

	static Theme fromVar(const juce::var& v)
	{
		Theme t;
		t.name       = v["name"].toString();
		t.background = juce::Colour::fromString(v["background"].toString());
		t.accent     = juce::Colour::fromString(v["accent"].toString());
		return t;
	}
};