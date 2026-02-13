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
    //Handling-type functions
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* broadcaster) override;

    //User interaction intent-functions
    void playBtnPressed();
    void stopBtnPressed();
    void pauseBtnPressed();
    void loadFile(const juce::File& file);
private:
    //Keeping track of the internal restart request. May not need the AppState one.
    bool restartRequested = false;
    ApplicationState& appState;
    AudioEngine& audioEngine;

};