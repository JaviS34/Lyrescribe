#include "ApplicationState.h"

//===========Transport Source Functions=======================

void ApplicationState::changePlaybackState(PlaybackState newPlaybackState){
    playbackState = newPlaybackState;
    sendChangeMessage();
}
/**
 * Sets whether the audio engine should attempt to restart playback from the beginning.
 * @param restartFlag The value to set the flag to
 */
void ApplicationState::setRestartPlaybackFlag(bool restartFlag){
    restartRequested = restartFlag;
    sendChangeMessage();
}
void ApplicationState::setFileLoadedFlag(bool fileLoaded){
    fileLoadedCorrectly = fileLoaded;
    sendChangeMessage();
}
void ApplicationState::setLoadedFileName(juce::String loadedFileName) {
    //clion suggestion, not sure of how efficient it is
    fileName = std::move(loadedFileName);
    sendChangeMessage();
}

