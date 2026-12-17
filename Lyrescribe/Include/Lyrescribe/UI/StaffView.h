#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "State/ThemeSettings.h"

#include <array>

class AppState;
class PianoKeyboard;

/**
 * Grand staff (treble + bass) beside the piano keyboard, showing the notes currently lit on the keys
 * as a chord of whole-note heads. There is no rhythm to show (it follows the playhead, like the keys),
 * so it reads as "what is sounding now". Each head's opacity is how sure the detector is, eased like
 * the keys: solid when certain, faint when not.
 *
 * Spelling: black keys are written as sharps. Notes far above/below the staves are drawn an octave
 * (or two) closer with an 8va / 8vb mark so the panel stays compact. C4 and above go on the treble
 * staff, the rest on the bass staff.
 */
class StaffView : public juce::Component {
public:
	StaffView(AppState& state, const PianoKeyboard& keyboard);

	/** Called by the keyboard after each animation frame; repaints only when something visibly changed. */
	void keyboardFrameUpdated();

	void paint(juce::Graphics& g) override;
	void resized() override;

private:
	struct Placement {
		int step = 0;           // diatonic position after any octave shift (C4 = 35)
		bool sharp = false;
		int ottava = 0;         // octaves shifted toward the staff (+ = drawn lower, marked 8va)
		bool treble = true;
	};
	static Placement place(int note);
	float yForStep(int step, bool treble) const;
	static juce::Path glyphOutline(juce::juce_wchar character);

	AppState& appState;
	const PianoKeyboard& keyboard;
	ThemeSettings themeSettings;

	juce::Path trebleClef, bassClef;      // glyph outlines, fitted to the staves at paint time
	std::array<float, 128> drawnAlpha {}; // opacity each head was last painted with
	juce::Rectangle<float> area;
	float halfSpace = 4.0f;               // vertical distance between a line and the next space
	float trebleBottomY = 0.0f, bassTopY = 0.0f;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StaffView)
};
