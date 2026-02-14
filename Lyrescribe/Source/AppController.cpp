//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

void AppController::timerCallback() {
    //update our position and app state
    appState.setPlaybackPosition(audioEngine.getCurrentPosition());
    if ((appState.getPlayheadMode() == PlayheadMode::Scrubbing) & keyboardScrubbing) {
        appState.setDispPlaybackPosSec(appState.getDispPlaybackPosSec()+(0.330*appState.getScrubDirection()));
    }
    else if (appState.getPlayheadMode() == PlayheadMode::FollowingTransport) {
        appState.setDispPlaybackPosSec(appState.getPlaybackPosition());
    }
}

void AppController::changeListenerCallback(juce::ChangeBroadcaster *broadcaster){
    if (broadcaster == &audioEngine) {
        //Playing audio?
        if (audioEngine.isPlaying()) {
            appState.changePlaybackState(PlaybackState::Playing);
        }
        //Not playing audio:
        else{
            //Were we trying to pause?
            if (appState.getPlaybackState() == PlaybackState::Pausing) {
                appState.changePlaybackState(PlaybackState::Paused);
                DBG("Paused");
            }
            //Were we trying to stop?
            else if (appState.getPlaybackState() == PlaybackState::Stopping) {
                //Stopped needs to be coupled to playback position of 0
                appState.changePlaybackState(PlaybackState::Stopped);
                DBG("Stopped");
                audioEngine.requestPlaybackPosition(0.0);
            }
        }
        //This should only notify about changes on whether playback is active or not
        //TODO implement updating of the state
        //TODO potentially move out of the listener callback section
        //Restart logic
        if (restartRequested && appState.getPlaybackState() == PlaybackState::Stopped) {
            restartRequested = false;
            audioEngine.requestStart();
        }
    }
}

void AppController::pausePlayback() {
    //If audio is playing, pause playback. Otherwise, do nothing
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        appState.changePlaybackState(PlaybackState::Pausing);
        audioEngine.requestStop();
    }
}
void AppController::restartPlayback() {
    restartRequested = true;
    appState.setRestartPlaybackFlag(true);
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        appState.changePlaybackState(PlaybackState::Stopping);
        audioEngine.requestStop();
    }
    else {
        appState.changePlaybackState(PlaybackState::Stopped);
    }
}
void AppController::stopPlayback() {
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        appState.changePlaybackState(PlaybackState::Stopping);
        //Only stop if playback is actually happening
        audioEngine.requestStop();
    }
    //If not playing sound, just change to stopped
    else {
        appState.changePlaybackState(PlaybackState::Stopped);
    }
    //Reset position on all cases
    audioEngine.requestPlaybackPosition(0.0);
}
void AppController::startPlayback() {
    //TODO what if it times out or there's an error?
    if (appState.getPlaybackState() != PlaybackState::Playing) {
        appState.changePlaybackState(PlaybackState::Starting);
        audioEngine.requestStart();
    }
}

void AppController::togglePlayback() {
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        pausePlayback();
    }
    else {
        startPlayback();
    }
    DBG("Toggled");
}

void AppController::playBtnPressed() {
    //if we're stopped or paused, start playback
    if (appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused){
        startPlayback();
        return;
    }
    //If playing, we will restart
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        restartPlayback();
    }
}
void AppController::stopBtnPressed() {
    //If playing, first pause playback
    if (appState.getPlaybackState() == PlaybackState::Playing){
        pausePlayback();
    }
    //If audio is not playing, stop the playback (reset playback to 0)
    else{
        stopPlayback();
    }
}
void AppController::pauseBtnPressed() {
    //If audio is playing, pause playback. Otherwise, do nothing
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        pausePlayback();
        return;
    }
}
void AppController::volumeSliderChanged(double newValue) {
    newValue/100;
}
void AppController::loadFile(const juce::File& file) {
    if  (audioEngine.loadFile(file)) {
        appState.setFileLoadedFlag(true);
        appState.setLoadedFileName(audioEngine.getFileName());
        appState.setLoadedFileLength(audioEngine.getFileLengthInSeconds());
    }
}

//TODO only allow one type of scrubbing (Ignore clicks while using keyboard)
void AppController::waveformClicked(double position) {
    //TODO need to work on this
    audioEngine.requestPlaybackPosition(position);
}

/**
 *
 * @param k Reference to the key pressed
 * @return Returns true if press was handled/consumed by the function.
 */
bool AppController::keyPressHandler(const juce::KeyPress &k) {
    //Passing these keys to our playback controls to handle
    if (k.getKeyCode() == togglePlaybackKey
        || k.getKeyCode() == customFastForwardKey
        || k.getKeyCode() == customRewindKey){

            //ignore if no file has been loaded
            if(appState.getFileLoadedFlag() == 0)
               return false;
            if (k.getKeyCode() == togglePlaybackKey) {
               if(appState.getPlaybackState() == PlaybackState::Playing){
                   pausePlayback();
                   return true;
               }
               if(appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused){
                   startPlayback();
                   return true;
               }
            }
            if (k.getKeyCode() == customRewindKey || k.getKeyCode() == customFastForwardKey){
               if(appState.getPlayheadMode()!=PlayheadMode::Scrubbing){
                   keyboardScrubbing = true;
                   appState.setPlayheadMode(PlayheadMode::Scrubbing);
                   appState.setScrubDirection(k.getKeyCode() == customFastForwardKey? 1 : -1);
                   if(appState.getPlaybackState() == PlaybackState::Playing){
                       appState.setWantsPlayback(true);
                       wasPlaying = true;
                       //pausePlayback();
                   }
                   else{
                       appState.setWantsPlayback(false);
                       wasPlaying = false;
                   }
               }
               return true;
            }

        }
    return false;
}

bool AppController::keyStateChanged(bool isKeyDown) {

    if(appState.getPlayheadMode()==PlayheadMode::Scrubbing){
        if(! juce::KeyPress::isKeyCurrentlyDown(customRewindKey) &&
        ! juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey)){

            appState.setPlaybackPosition(appState.getDispPlaybackPosSec());
            appState.setPlayheadMode(PlayheadMode::FollowingTransport);
            audioEngine.requestPlaybackPosition(appState.getDispPlaybackPosSec());
            keyboardScrubbing = false;
            //TODO move this to the app state interaction.
            if(appState.getWantsPlayback()) {
                startPlayback();
            }
        }
        //consumed the event even though we didn't do anything yet.
        return true;
    }
    //did not consume the event
    return false;
}

//Aux functions
float dBToVolume(float const dB){
    return powf(10.0f, 0.05f * dB);
}
float VolumeTodB(float const volume) {
    return 20.0f * log10f(volume);
}


