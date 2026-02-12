//
// Created by Javier Sauceda on 2/11/26.
//
#pragma once
#include "ApplicationState.h"
#include "AudioEngine.h"

class AppController : public juce::ChangeListener, public juce::Timer {
public:
    AppController(ApplicationState& state, AudioEngine& engine) :
        appState(state), audioEngine(engine) {
        audioEngine.addChangeListener(this);
        startTimerHz(30);
    }
    void timerCallback() override {

    }
    void changeListenerCallback(juce::ChangeBroadcaster* broadcaster) override {
        if (broadcaster != nullptr) {
            return;
        }
    }

    void playPressed() {
        //if (appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused)
            {
            //if we're stopped or paused, restart playback

            audioEngine.requestStart();
            return;
        }
    }
    void stopPressed();
    void pausePressed();
    void fileSelected(const juce::File& file);
private:
    ApplicationState& appState;
    AudioEngine& audioEngine;

};