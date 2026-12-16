#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <utility>

#include "Audio/AudioEngine.h"
#include "State/AppState.h"
#include "Playback/AppController.h"
#include "UI/RulerComponent.h"
#include "UI/TimeAxis.h"

#include "Platform/Haptics.h"


// WaveformDisplay.h
class WaveformDisplay : public juce::Component,
	public juce::ChangeListener,
	public juce::Timer
{
public:
	WaveformDisplay(AppState& settings, AppController& controller, juce::AudioThumbnail& thumbnailIn):
	appState(settings),
	appController(controller),
	thumbnail(thumbnailIn),
	themeSettings(appState.getThemeSettings()),
	rulerComponent(settings, controller)
	{
		//TODO review whether this is the right solution to things
		addAndMakeVisible(rulerComponent);
		setWantsKeyboardFocus(false);
		appState.addChangeListener(this);
		thumbnail.addChangeListener(this);
		startTimerHz(160);
		themeSettings.onChange = [this] {repaint();};
	}

	~WaveformDisplay() override {
		appState.removeChangeListener(this);
		thumbnail.removeChangeListener(this);
	}

	void timerCallback() override;


	void mouseDown(const juce::MouseEvent& e) override;
	void mouseDrag(const juce::MouseEvent& e) override;
	void mouseUp(const juce::MouseEvent& e) override;
	void smoothScrub(double seconds);

	//getting our private playhead mode
	void requestPlayheadPosition(double timeInSeconds);

	void resized() override;

	/**
	 * The time range (seconds) currently shown across the waveform and ruler.
	 * Reset to the whole file on load. This is the hook for zoom/scroll: change
	 * the range and the waveform, playhead, mouse mapping and ruler all follow.
	 */
	void setVisibleRange(juce::Range<double> newRange);
	juce::Range<double> getVisibleRange() const { return visibleRange; }

private:
	AppState& appState;
	AppController& appController;
	juce::AudioThumbnail& thumbnail;
	ThemeSettings themeSettings;
	RulerComponent rulerComponent;


	void paint(juce::Graphics& g) override {
		//Our bounds for the waveform
		auto thumbnailBounds = getLocalBounds();
		// Check if file is loaded via our appState (can also use thumbnail.getNumChannels() == 0)
		if (!appState.getFileLoadedFlag()) {
			paintIfNoFileLoaded(g, thumbnailBounds);
		}
		else {
			paintIfFileLoaded(g, thumbnailBounds);
		}
	}

	void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	//in case the thumbnail changes
	void changeListenerCallback(juce::ChangeBroadcaster* source) override;
	void applyTheme(const ThemeSettings& t)
	{
		themeSettings = t;
		repaint(); // triggers paint() with new colours
	}

	//peak detection for haptics
	void checkForPeakCrossing(double lastTime, double currentTime);
	void tryTriggerHaptic();

	//================Play Head ===========================
	juce::Rectangle<int> looStartArea;
	juce::Rectangle<int> looEndArea;
	double lastDragPos = -1.0;
	juce::uint32 lastHapticTime = 0;

	//loop time belongs to appcontroller, get from there.

	double displayedTime = 0.0;
	double targetTime = 0.0;
	double startTime = 0.0;

	double seekProgress = 1.0; // 1 = not animating
	double const seekDuration = 0.1; //seek duration in seconds
	int scrubDirection = 0; //1 for forwards, -1 for backwards

	int timerRateHz = 160;

	//animating our playhead movement
	void animatePlayhead(double timeToShift, double duration);

	//================Timeline layout =====================
	juce::Rectangle<float> waveformBox; // box the waveform is drawn in (directly below the ruler)
	juce::Path waveformOutline;         // waveformBox with a square top (joins the ruler) and rounded bottom
	juce::Rectangle<float> plotArea;    // waveformBox minus inset: where time is mapped to x
	juce::Range<double> visibleRange;   // seconds shown across plotArea; empty when no file
	juce::String visibleRangeFilePath;  // file the current visibleRange was reset for

	juce::Range<float> plotPixels() const { return { plotArea.getX(), plotArea.getRight() }; }
	float timeToX(double seconds) const;
	double xToTime(float mouseX) const;

};
