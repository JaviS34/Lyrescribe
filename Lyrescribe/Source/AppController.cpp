//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

void AppController::playPressed() {
    //if (appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused)
    {
        //if we're stopped or paused, restart playback

        audioEngine.requestStart();
        return;
    }
}

void AppController::stopPressed() {
    if (appState.getPlaybackState() == PlaybackState::Playing){
        appState.changePlaybackState(PlaybackState::Pausing);
        //audioEngine.requestPause();
        return;
    }
    if(appState.getPlaybackState() == PlaybackState::Paused){
        appState.changePlaybackState(PlaybackState::Stopped);
        //audioEngine.requestStop();
        return;
    }
}
void AppController::pausePressed() {
    if (appState.getPlaybackState() == PlaybackState::Playing)
        appState.changePlaybackState(PlaybackState::Pausing);
    //audioEngine.requestPause();
}
void AppController::fileSelected(const juce::File& file) {

}


