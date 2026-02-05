#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Audio/AudioEngine.h"
#include "State/AudioState.h"
#include "GLOBAL_CONSTANTS.h"
#include "Haptics/Haptics.h"

// WaveformDisplay.h
class WaveformDisplay : public juce::Component,
                        private juce::ChangeListener,
                        public juce::Timer
{
public:
    WaveformDisplay(AudioState& state, AudioEngine& engine, juce::AudioThumbnail& thumbnailIn)
            : audioState(state), audioEngine(engine),thumbnail(thumbnailIn)
    {
        audioState.addChangeListener(this);
        thumbnail.addChangeListener(this);
        //starting our play head. Updates every 40ms
        startTimerHz(timerRateHz);

    }

    ~WaveformDisplay() override
    {
        audioState.removeChangeListener(this);
        thumbnail.removeChangeListener(this);
    }

    void timerCallback() override;
    void paint(juce::Graphics& g) override
    {
        //Our bounds for the waveform
        auto thumbnailBounds = getLocalBounds();

        // Check if file is loaded via our audioState (can also use thumbnail.getNumChannels() == 0)
        if (!audioState.getFileLoadedFlag())
            paintIfNoFileLoaded(g, thumbnailBounds);
        else
            paintIfFileLoaded(g, thumbnailBounds);
    }


    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp   (const juce::MouseEvent& e) override;
    void smoothScrub (double seconds);

private:
    static void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
    void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
        /*
        if (audioState.getPlaybackState()==PlaybackState::Playing)
        {
            seekProgress = 1.0;
            displayedTime = audioEngine.getCurrentPosition();
        }
            repaint();
            */
    }

    //peak detection for haptics
    void checkForPeakCrossing(double lastTime, double currentTime);
    void tryTriggerHaptic();

    //================Play Head ===========================

    AudioState& audioState;
    AudioEngine& audioEngine;
    juce::AudioThumbnail& thumbnail;

    //Scrubbing functions
    //bool isScrubbing = false;
    bool wasPlaying = false;
    //bool isAnimatingSeek = false;

    //double lastPlayHeadTime = 0.0f;
    //double currentPlayHeadTime = 0.0f;
    double lastDragTime = -1.0;
    juce::uint32 lastHapticTime = 0;

    double displayedTime = 0.0;
    double targetTime = 0.0;
    double startTime = 0.0;

    double seekProgress = 1.0; // 1 = not animating
    double const seekDuration = 0.1; //seek duration in seconds

    int timerRateHz = 165;

    enum class PlayheadMode
    {
        FollowingTransport,
        AnimatingSeek,
        Scrubbing
    };
    PlayheadMode playheadMode = PlayheadMode::FollowingTransport;

    double xToTime (float mouseX) const;
};
