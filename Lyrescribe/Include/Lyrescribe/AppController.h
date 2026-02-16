//
// Created by Javier Sauceda on 2/11/26.
//
#pragma once
#include "ApplicationState.h"
#include "AudioEngine.h"


class AppController : public juce::ChangeListener, public juce::Timer {
public:
    AppController(ApplicationState& state, AudioEngine& engine, juce::ApplicationCommandManager& commandManager) :
        appState(state), audioEngine(engine), appCommandManager(commandManager) {
        audioEngine.addChangeListener(this);
        startTimerHz(30);
    }
    //Handling-type functions
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* broadcaster) override;

    //User interaction intent-functions
    void playBtnPressed     ();
    void stopBtnPressed     ();
    void pauseBtnPressed    ();
    void volumeSliderChanged(double newValue) const;

    void timeLabelEdited(const juce::String &newTime);
    //void waveformClicked    (double position);
    void loadFile           (const juce::File& file) const;
    bool keyPressHandler    (const juce::KeyPress &k);
    bool keyStateChanged    (bool isKeyDown);

    void pausePlayback      ();
    void stopPlayback       ();
    void startPlayback      ();
    void restartPlayback    ();
    void togglePlayback     ();
    void setPlayheadMode    (PlayheadMode mode);

    /**
     * Sets the application state's visual position variable to the value give.
     * Does NOT affect playback directly.
     * @param position The VISUAL playback position to store in our app state
     */
    void setStateVisualPlaybackPosition  (double position){appState.setVisualPlaybackPosition(position);}

    /**
     *Sets the actual playback position by making a call to the audio engine.
     * @param position The position to request playback from.
     */
    void requestPlaybackPosition(double position);

private:
    //Keeping track of the internal restart request. May not need the AppState one.
    bool restartRequested       =    false;
    bool wasPlaying             =    false;
    bool keyboardScrubbing      =    false;


    ApplicationState& appState;
    AudioEngine& audioEngine;
    juce::ApplicationCommandManager& appCommandManager;

    //Keyboard bindings
    int togglePlaybackKey       =    juce::KeyPress::spaceKey;
    int customFastForwardKey    =    juce::KeyPress::rightKey;
    int customRewindKey         =    juce::KeyPress::leftKey;


    /**
    * Sets the application state's "actual position" variable to the value give.
    * Does NOT affect playback directly.
    * @param position The  "actual playback position" to store in our app state
    */
    void setStatePlaybackPosition       (double position){appState.setPlaybackPosition(position);}

};