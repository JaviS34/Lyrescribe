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
#include "UI/WaveformOverview.h"
#include "Audio/WaveformPeaks.h"

#include "Platform/Haptics.h"


// WaveformDisplay.h
class WaveformDisplay : public juce::Component,
	public juce::ChangeListener
{
public:
	WaveformDisplay(AppState& settings, AppController& controller, WaveformPeaks& peaksIn):
	appState(settings),
	appController(controller),
	peaks(peaksIn),
	themeSettings(appState.getThemeSettings()),
	rulerComponent(settings, controller),
	overview(settings, controller, peaksIn)
	{
		//TODO review whether this is the right solution to things
		addAndMakeVisible(rulerComponent);
		addAndMakeVisible(overview);
		overview.onVisibleRangeRequested = [this](juce::Range<double> r) {
			// Same length = the window was moved (scroll), different = an edge was dragged (zoom).
			if (r.getLength() == visibleRange.getLength())
				noteManualScroll();
			setVisibleRange(r);
		};

		// Empty-state "Open File..." button, centred under the "No File Loaded" text.
		addChildComponent(openFileButton);
		openFileButton.onClick = [this] { appController.loadFile(); };
		addChildComponent(youTubeButton);
		youTubeButton.onClick = [this] { if (onOpenFromYouTube) onOpenFromYouTube(); };
		styleOpenFileButton();
		setWantsKeyboardFocus(false);
		appState.addChangeListener(this);
		peaks.addChangeListener(this);
		themeSettings.onChange = [this] { styleOpenFileButton(); repaint(); };
		updateEmptyState();
	}

	~WaveformDisplay() override {
		appState.removeChangeListener(this);
		peaks.removeChangeListener(this);
	}

	/** Called once per display refresh (vblank): advances the playhead, follows it, repaints if needed. */
	void onFrame(double frameTimestampSeconds);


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

	//================Zoom / scroll =======================
	/** factor < 1 zooms in, > 1 zooms out; anchorTime stays at the same screen position. */
	void zoomBy(double factor, double anchorTime);
	void zoomToFit();
	void scrollBy(double seconds);
	/** Where keyboard zoom centres: the playhead if it's on screen, else the middle of the view. */
	double getZoomAnchor() const;

	void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
	void mouseMagnify(const juce::MouseEvent& e, float scaleFactor) override;

private:
	AppState& appState;
	AppController& appController;
	WaveformPeaks& peaks;
	ThemeSettings themeSettings;
	RulerComponent rulerComponent;
	WaveformOverview overview;


	void paint(juce::Graphics& g) override {
		//Our bounds for the waveform
		auto thumbnailBounds = getLocalBounds();
		// Check if file is loaded via our appState (can also use peaks.getNumChannels() == 0)
		if (!appState.getFileLoadedFlag()) {
			paintIfNoFileLoaded(g, thumbnailBounds);
		}
		else {
			paintIfFileLoaded(g, thumbnailBounds);
		}
	}

	void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	//in case the peak data or loaded file changes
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

	int timerRateHz = 160; // only used by the unfinished animatePlayhead()

	//animating our playhead movement
	void animatePlayhead(double timeToShift, double duration);

	//================Timeline layout =====================
	juce::Rectangle<float> waveformBox; // box the waveform is drawn in (directly below the ruler)
	juce::Path waveformOutline;         // waveformBox with a square top (joins the ruler) and rounded bottom
	juce::Rectangle<float> plotArea;    // waveformBox minus inset: where time is mapped to x
	juce::Range<double> visibleRange;   // seconds shown across plotArea; empty when no file
	juce::String visibleRangeFilePath;  // file the current visibleRange was reset for

	juce::Range<float> plotPixels() const { return { plotArea.getX(), plotArea.getRight() }; }
	double getMinVisibleLength() const;
	void followPlayhead();
	/** Manual scrolling turns following off (FollowMode::off) so the view never fights the user. */
	void noteManualScroll();

	//================Empty state ========================
	juce::TextButton openFileButton { "Open File..." };
	juce::TextButton youTubeButton { "From YouTube..." };
public:
	std::function<void()> onOpenFromYouTube; // set by MainComponent (opens the import window)
private:
	void styleOpenFileButton();
	void updateEmptyState();
	float timeToX(double seconds) const;
	double xToTime(float mouseX) const;

	//================Frame clock =========================
	// What was last drawn; a frame only repaints when one of these changed (or while playing),
	// so the app idles at ~0% CPU but animates at the display's full rate (120 Hz on ProMotion).
	struct FrameState {
		double playhead = -1.0, lastClicked = -1.0, loopStart = 0.0, loopEnd = 0.0;
		juce::Range<double> view;
		bool looping = false;
		bool operator== (const FrameState&) const = default;
	};
	FrameState lastFrameState;

	// Declared last: starts calling onFrame() as soon as it's constructed.
	juce::VBlankAttachment vblankAttachment { this, [this](double timestampSec) { onFrame(timestampSec); } };

};
