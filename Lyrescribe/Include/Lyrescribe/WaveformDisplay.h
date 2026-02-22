#pragma once
#include <juce_core/juce_core.h>

#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "AudioEngine.h"
#include "ApplicationState.h"
#include "AppController.h"
#include "CustomLookAndFeel.h"
#include "GLOBAL_CONSTANTS.h"
#include "Haptics.h"



// WaveformDisplay.h
class WaveformDisplay : public juce::Component,
	public juce::ChangeListener,
	public juce::Timer,
	public ThemeManager::Listener
{
public:

	WaveformDisplay(ApplicationState& state, AppController& controller, juce::AudioThumbnail& thumbnailIn)
		: appState(state), appController(controller), thumbnail(thumbnailIn) {

		ThemeManager::getInstance().addListener(this);
		applyTheme(ThemeManager::getInstance().getCurrent());

		//TODO review whether this is the right solution to things
		setWantsKeyboardFocus(false);
		appState.addChangeListener(this);
		thumbnail.addChangeListener(this);
		startTimerHz(160);
	}

	~WaveformDisplay() override {
		appState.removeChangeListener(this);
		thumbnail.removeChangeListener(this);
		ThemeManager::getInstance().removeListener(this);
	}

	void themeChanged(const Theme& t) override
	{
		applyTheme(t);
	}

	void timerCallback() override;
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

	void mouseDown(const juce::MouseEvent& e) override;
	void mouseDrag(const juce::MouseEvent& e) override;
	void mouseUp(const juce::MouseEvent& e) override;
	void smoothScrub(double seconds);

	//void drawContainer(juce::Graphics& g, juce::Rectangle<float> bounds, bool isRounded);

	//getting our private playhead mode
	void requestPlayheadPosition(double timeInSeconds);



private:
	ApplicationState& appState;
	AppController& appController;
	juce::AudioThumbnail& thumbnail;

	static void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	//in case the thumbnail changes
	void changeListenerCallback(juce::ChangeBroadcaster* source) override {
		if (source == &thumbnail) {
			repaint();
		}
	}
	void applyTheme(const Theme& t)
	{
		currentTheme = t;
		repaint(); // triggers paint() with new colours
	}
	Theme currentTheme;

	//peak detection for haptics
	void checkForPeakCrossing(double lastTime, double currentTime);
	void tryTriggerHaptic();


	//================Play Head ===========================
	juce::Rectangle<int> playHeadArea;
	bool wasPlaying = false;
	double lastDragPos = -1.0;
	juce::uint32 lastHapticTime = 0;

	double displayedTime = 0.0;
	double targetTime = 0.0;
	double startTime = 0.0;

	double seekProgress = 1.0; // 1 = not animating
	double const seekDuration = 0.1; //seek duration in seconds
	int scrubDirection = 0; //1 for forwards, -1 for backwards

	int timerRateHz = 160;

	//animating our playhead movement
	void animatePlayhead(double timeToShift, double duration);
	//PlayheadMode playheadMode = PlayheadMode::FollowingTransport;

	double xToTime(float mouseX) const;

};
