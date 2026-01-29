#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Audio/AudioEngine.h"
#include "State/AudioState.h"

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
        //starting our playhead. updates every 40ms
        startTimerHz(165);

    }

    ~WaveformDisplay() override
    {
        audioState.removeChangeListener(this);
        thumbnail.removeChangeListener(this);
    }

    void timerCallback() override{
        repaint();
    }
    void paint(juce::Graphics& g) override
    {//TODO what sets this size????
        auto thumbnailBounds = getLocalBounds();
        constexpr float cornerRoundness = 5.0f;

        //=========playhead================
        //length in seconds
        auto audioLength = (float) thumbnail.getTotalLength();
        auto audioPosition = (float) audioEngine.getCurrentPosition();
        //percentage of file in seconds in scaled by our width, offset by out x coordinate
        auto drawPosition = (audioPosition / audioLength) * (float) thumbnailBounds.getWidth()
                            + (float) thumbnailBounds.getX();

        //g.drawLine(drawPosition, (float) thumbnailBounds.getY(), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);
        juce::Rectangle<int> playHeadAread (drawPosition,thumbnailBounds.getY(),2.0f,thumbnailBounds.getHeight());
        g.setColour(juce::Colours::darkorange);
        g.fillRoundedRectangle(thumbnailBounds.getIntersection(playHeadAread).toFloat(), cornerRoundness);

        //need to restore the original clip region
        //g.restoreState();

        // Check if file is loaded via the thumbnail
        if (thumbnail.getNumChannels() == 0)
            paintIfNoFileLoaded(g, thumbnailBounds);
        else
            paintIfFileLoaded(g, thumbnailBounds);
    }

private:
    static void paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);

    void paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);

    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
            repaint();
    }

    AudioState& audioState;
    AudioEngine& audioEngine;
    juce::AudioThumbnail& thumbnail;
};
