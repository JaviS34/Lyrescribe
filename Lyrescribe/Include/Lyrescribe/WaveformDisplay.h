#pragma once
#include <juce_core/juce_core.h>

#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "AudioEngine.h"
#include "AppSettings.h"
#include "AppController.h"
#include "CustomLookAndFeel.h"
#include "GLOBAL_CONSTANTS.h"
#include "Haptics.h"

class RulerComponent : public juce::Component, public juce::ChangeListener {
public:
    RulerComponent(AppController& controller)
        : appController(controller) {
        appController.addChangeListener(this);
    }

    ~RulerComponent() override {
        appController.removeChangeListener(this);
    }

    enum class RulerUnitType {
        seconds,
        bars
    };

    void setRulerType(RulerUnitType rulerUnitType_) { rulerUnitType = rulerUnitType_; }

    void setEndpoints(double leftEndpoint, double rightEndpoint) {
        if (rulerUnitType != RulerUnitType::seconds) return;
        rulerLeftEndpoint  = leftEndpoint;
        rulerRightEndpoint = rightEndpoint;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        if (!fileLoaded) {
            g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);
            g.drawFittedText("File Not Loaded", getLocalBounds(),
                             juce::Justification::centred, 1);
            return;
        }

        g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);

        const double visibleDuration = rulerRightEndpoint - rulerLeftEndpoint;
        if (visibleDuration <= 0.0) return;

        const double interval = getTickInterval(visibleDuration);
        const float  height   = static_cast<float>(getHeight());
        const double firstTick = std::ceil(rulerLeftEndpoint / interval) * interval;

        g.setColour(juce::Colours::white);

        for (double t = firstTick; t <= rulerRightEndpoint; t += interval) {
            const float x = timeToX(t);
            const bool isWhole = (std::fmod(t, 1.0) < 0.001);
            const float tickHeight = isWhole ? height : height * 0.5f;

            g.drawVerticalLine(static_cast<int>(x), 0.0f, tickHeight);

            if (isWhole) {
                const int totalSeconds = static_cast<int>(std::round(t));
                const int mins = totalSeconds / 60;
                const int secs = totalSeconds % 60;

                juce::String label = mins > 0
                    ? juce::String(mins) + ":" + juce::String(secs).paddedLeft('0', 2)
                    : juce::String(secs) + "s";

                g.drawText(label,
                           static_cast<int>(x) + 3, 0, 50, static_cast<int>(height),
                           juce::Justification::centredLeft, false);
            }
        }
    }

    void resized() override {}

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        if (source == &appController) {
            fileLoaded = appController.getLoadedFileFlag();
            // Reset endpoints to show the full file when loaded
            if (fileLoaded) {
                rulerLeftEndpoint  = 0.0;
                rulerRightEndpoint = appController.getLoadedFileLengthSeconds();
            }
            repaint();
        }
    }

    float timeToX(double seconds) const {
        double ratio = (seconds - rulerLeftEndpoint) / (rulerRightEndpoint - rulerLeftEndpoint);
        return static_cast<float>(ratio * getWidth());
    }

    double getTickInterval(double visibleDuration) const {
        double rawInterval = visibleDuration / (getWidth() / 80.0);
        const double candidates[] = { 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0, 300.0 };
        for (double c : candidates)
            if (c >= rawInterval)
                return c;
        return 300.0;
    }

    RulerUnitType rulerUnitType    { RulerUnitType::seconds };
    double rulerLeftEndpoint       = 0.0;
    double rulerRightEndpoint      = 30.0;  // overwritten on file load
    bool   fileLoaded              = false;

    AppController& appController;
};
// WaveformDisplay.h
class WaveformDisplay : public juce::Component,
	public juce::ChangeListener,
	public juce::Timer
{
public:
	WaveformDisplay(AppSettings& settings, AppController& controller, juce::AudioThumbnail& thumbnailIn):
	appSettings(settings),
	appController(controller),
	thumbnail(thumbnailIn),
	themeSettings(appSettings.getThemeSettings()),
	rulerComponent(controller)
	{
		//TODO review whether this is the right solution to things
		addAndMakeVisible(rulerComponent);
		setWantsKeyboardFocus(false);
		appSettings.addChangeListener(this);
		thumbnail.addChangeListener(this);
		startTimerHz(160);
		themeSettings.onChange = [this] {repaint();};
	}

	~WaveformDisplay() override {
		appSettings.removeChangeListener(this);
		thumbnail.removeChangeListener(this);
		//ThemeManager::getInstance().removeListener(this);
	}

	void timerCallback() override;


	void mouseDown(const juce::MouseEvent& e) override;
	void mouseDrag(const juce::MouseEvent& e) override;
	void mouseUp(const juce::MouseEvent& e) override;
	void smoothScrub(double seconds);

	//void drawContainer(juce::Graphics& g, juce::Rectangle<float> bounds, bool isRounded);

	//getting our private playhead mode
	void requestPlayheadPosition(double timeInSeconds);

private:
	AppSettings& appSettings;
	AppController& appController;
	juce::AudioThumbnail& thumbnail;
	ThemeSettings themeSettings;
	RulerComponent rulerComponent;


	void paint(juce::Graphics& g) override {
		//Our bounds for the waveform
		auto thumbnailBounds = getLocalBounds();
		// Check if file is loaded via our appSettings (can also use thumbnail.getNumChannels() == 0)
		if (!appSettings.getFileLoadedFlag()) {
			paintIfNoFileLoaded(g, thumbnailBounds);
		}
		else {
			paintIfFileLoaded(g, thumbnailBounds);
		}
	}

	void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
	//in case the thumbnail changes
	void changeListenerCallback(juce::ChangeBroadcaster* source) override {
		if (source == &thumbnail) {
			repaint();
		}
	}
	void applyTheme(const ThemeSettings& t)
	{
		themeSettings = t;
		repaint(); // triggers paint() with new colours
	}

	//peak detection for haptics
	void checkForPeakCrossing(double lastTime, double currentTime);
	void tryTriggerHaptic();

	//================Play Head ===========================
	juce::Rectangle<int> playHeadArea;
	juce::Rectangle<int> looStartArea;
	juce::Rectangle<int> looEndArea;
	juce::Rectangle<int> lastPlayHeadArea;
	bool wasPlaying = false;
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

	double timeToX(double t) const;
	double xToTime(double x) const;

	//PlayheadMode playheadMode = PlayheadMode::FollowingTransport;
	double xToTime(float mouseX) const;

};
