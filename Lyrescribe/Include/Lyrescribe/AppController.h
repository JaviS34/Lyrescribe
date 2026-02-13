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
    void waveformClicked(double position);
    void loadFile(const juce::File& file);
    bool keyPressHandler(const juce::KeyPress &k);
    bool keyStateChanged(bool isKeyDown);

    void pausePlayback();
    void stopPlayback();
    void startPlayback();
    void restartPlayback();

private:
    //Keeping track of the internal restart request. May not need the AppState one.
    bool restartRequested = false;
    bool wasPlaying = false;
    bool keyboardScrubbing = false;
    ApplicationState& appState;
    AudioEngine& audioEngine;

    //Keyboard bindings
    int togglePlaybackKey =     juce::KeyPress::spaceKey;
    int customFastForwardKey =  juce::KeyPress::rightKey;
    int customRewindKey =       juce::KeyPress::leftKey;

};