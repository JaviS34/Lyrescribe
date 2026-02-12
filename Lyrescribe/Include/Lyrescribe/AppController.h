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
        if (broadcaster == &audioEngine) {
            if (appState.getPlaybackState() == PlaybackState::Playing) {
                DBG("Playing");
            }
            else {
                DBG("Stopped");
            }

        }
    }

    void playPressed();
    void stopPressed();
    void pausePressed();
    void fileSelected(const juce::File& file);
private:
    ApplicationState& appState;
    AudioEngine& audioEngine;

};