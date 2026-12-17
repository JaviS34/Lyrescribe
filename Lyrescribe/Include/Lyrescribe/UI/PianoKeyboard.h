#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/NoteAnalyzer.h"
#include "Playback/AppController.h"
#include "State/AppState.h"

#include <array>

/**
 * 88-key keyboard (A0..C8) that lights up the notes detected at the playhead, with a "light strip"
 * above it: a continuous density bar that glows where the spectrum matches notes strongly and
 * stays dark where nothing matches. Pressing a key plays a sine preview for as long as the mouse is
 * held (dragging glides across keys).
 *
 * Zoom: the keys are laid out at a white-key width (auto from PIANO_DEFAULT_WHITE_KEY_WIDTH until the
 * user zooms) and scrolled by `firstWhite`; a thin scroll bar appears under the keys when they don't
 * all fit. Cmd+scroll / pinch zooms around the mouse, scrolling pans. Lit notes out of view glow at
 * that edge of the keyboard.
 *
 * Animation runs on the display's vblank like WaveformDisplay: each frame it asks the analyzer for
 * the playhead position, then eases every key toward its target (attack/release time constants
 * from NoteAnalysisSettings), so notes fade in and out instead of flickering. Only what changed is
 * repainted (the keys whose fill moved, the strip, the spectrum when a new analysis arrives), and paint
 * skips anything outside the clip, so a mostly static keyboard costs almost nothing per frame.
 */
class PianoKeyboard : public juce::Component, private juce::ScrollBar::Listener {
public:
	PianoKeyboard(AppState& state, AppController& controller);
	~PianoKeyboard() override;

	static constexpr int lowestKey = 21;   // A0
	static constexpr int highestKey = 108; // C8
	static bool isBlackKey(int note) { const int pc = ((note % 12) + 12) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
	static juce::String getNoteName(int note) { return juce::MidiMessage::getMidiNoteName(note, true, true, 4); }

	/** Key under `position`, or -1. Black keys win where they overlap white ones. */
	int getNoteAt(juce::Point<float> position) const;
	juce::Rectangle<float> getKeyBounds(int note) const { return keyBounds[(size_t) note]; }
	/** Smoothly displayed level of a key (0..1), for tests. */
	float getDisplayedLevel(int note) const { return displayedLevel[(size_t) note]; }

	void paint(juce::Graphics& g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent& e) override;
	void mouseDrag(const juce::MouseEvent& e) override;
	void mouseUp(const juce::MouseEvent& e) override;
	void mouseMove(const juce::MouseEvent& e) override;
	void mouseExit(const juce::MouseEvent& e) override;
	void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
	void mouseMagnify(const juce::MouseEvent& e, float scaleFactor) override;
	/** Zoom so `whiteKeys` white keys are visible (clamped), keeping the key under `anchorX` in place. */
	void zoomTo(float whiteKeys, float anchorX);
	float getVisibleWhiteKeys() const { return keysArea.getWidth() / whiteKeyWidth; }
	void visibilityChanged() override;

	/** One animation step (normally from the vblank; public so tests can drive it). */
	void onFrame(double timestampSeconds);

	/** How sure the detector is about `note` right now (0..1, eased like the key fills; 0 = not lit). */
	float getNoteConfidence(int note) const { return note >= 0 && note < 128 ? displayedConfidence[(size_t) note] : 0.0f; }
	/** Called after each animation frame (the staff view follows the keys with this). */
	std::function<void()> onFrameUpdated;

private:
	void layoutKeys();
	void scrollBarMoved(juce::ScrollBar*, double newRangeStart) override;
	static int countWhiteKeys();
	static int whiteIndexOf(int note); // index among the white keys from A0 (a black key: the one below)
	void drawEdgeGlow(juce::Graphics& g) const;
	void styleScrollBar();
	void updateHover(juce::Point<float> position); // after the keys move under a still mouse
	juce::Rectangle<int> hoverLabelBounds(int note) const;
	float xForNote(double note) const; // fractional notes interpolate between key centres
	void drawStrip(juce::Graphics& g) const;
	void drawSpectrumLine(juce::Graphics& g) const;
	void drawWhiteKey(juce::Graphics& g, int note) const;
	void drawBlackKey(juce::Graphics& g, int note) const;
	void drawTuningTick(juce::Graphics& g, int note) const;
	juce::Colour stripColour(float strength) const;
	juce::Colour litColour() const;
	void pressNote(int note);   // momentary preview: starts `note`, stops the previous one
	void releaseNote(); // saturated version of the waveform colour for detected keys
	juce::Rectangle<int> dirtyBoundsForKey(int note) const;

	AppState& appState;
	AppController& appController;
	ThemeSettings themeSettings;

	juce::Rectangle<float> spectrumArea, stripArea, keysArea; // spectrumArea is empty when hidden
	std::array<juce::Rectangle<float>, 128> keyBounds {};
	float whiteKeyWidth = 10.0f;
	float userWhiteKeyWidth = 0.0f; // 0 = automatic (default width); set by zooming
	double firstWhite = -1.0;       // white-key index at the left edge (fractional); < 0 = not placed yet
	juce::ScrollBar scrollBar { false };
	float edgeGlowLeft = 0.0f, edgeGlowRight = 0.0f; // strongest lit note out of view on each side

	NoteAnalysisFrame frame;           // latest analysis
	NoteAnalysisSettings settings;     // latest settings (display parameters)
	std::array<float, 128> displayedLevel {};    // animated key fill
	std::array<float, 128> displayedStrength {}; // animated strip
	std::array<float, 128> displayedCents {};
	std::array<float, 128> displayedConfidence {}; // raw detector level, eased (no 65% floor)
	std::array<bool, 128> drawnPressed {};
	// What is on screen, to decide what needs repainting (the animation state always advances).
	std::array<float, 128> drawnLevel {}, drawnCents {};
	std::array<float, 128> drawnStrength {};
	double lastFrameTimestamp = -1.0;
	double drawnSpectrumTime = -1.0; // analysis time of the spectrum currently on screen

	int mouseNote = -1; // key held by the mouse (its tone is sounding)
	int hoverNote = -1;

	// Declared last: starts calling onFrame() as soon as it exists.
	juce::VBlankAttachment vblank { this, [this](double ts) { onFrame(ts); } };

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoKeyboard)
};
