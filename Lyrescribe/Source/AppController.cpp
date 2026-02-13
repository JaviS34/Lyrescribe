//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

void AppController::timerCallback() {
    //update our position and app state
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
            }
            //Were we trying to stop?
            else if (appState.getPlaybackState() == PlaybackState::Stopping) {
                //Stopped needs to be coupled to playback position of 0
                appState.changePlaybackState(PlaybackState::Stopped);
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


void AppController::playBtnPressed() {
    //if we're stopped or paused, start playback
    if (appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused){
        appState.changePlaybackState(PlaybackState::Starting);
        audioEngine.requestStart();
        return;
    }
    //If playing, we will restart
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        restartRequested = true;
        appState.setRestartPlaybackFlag(true);

        appState.changePlaybackState(PlaybackState::Stopping);
        audioEngine.requestStop();
    }
}

void AppController::stopBtnPressed() {
    //If playing, first pause playback
    if (appState.getPlaybackState() == PlaybackState::Playing){
        appState.changePlaybackState(PlaybackState::Pausing);
        audioEngine.requestStop();
        return;
    }
    //If audio is not playing, stop the playback (reset playback to 0)
    else{
        appState.changePlaybackState(PlaybackState::Stopped);
        audioEngine.requestPlaybackPosition(0.0);
        return;
    }
}
void AppController::pauseBtnPressed() {
    //If audio is playing, pause playback. Otherwise, do nothing
    if (appState.getPlaybackState() == PlaybackState::Playing) {
        appState.changePlaybackState(PlaybackState::Pausing);
        audioEngine.requestStop();
        return;
    }
}
void AppController::loadFile(const juce::File& file) {
   if  (audioEngine.loadFile(file)) {
       appState.setFileLoadedFlag(true);
       appState.setLoadedFileName(audioEngine.getFileName());
       appState.setLoadedFileLength(audioEngine.getFileLengthInSeconds());
   }
}


