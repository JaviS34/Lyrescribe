#include "ApplicationState.h"

#include <utility>


//===========Transport Source Functions=======================

/**
 * Returns the current audio state contained in the ApplicationState object.
 * @return the
 */
PlaybackState ApplicationState::getPlaybackState()
{
    return playbackState;
}

void ApplicationState::changePlaybackState(PlaybackState newPlaybackState)
{
    playbackState = newPlaybackState;
    sendChangeMessage();
}
/**
 * Sets whether the audio engine should attempt to restart playback from the beginning.
 * @param restartFlag The value to set the flag to
 */
void ApplicationState::setRestartPlaybackFlag(bool restartFlag)
{
    restartRequested = restartFlag;
    sendChangeMessage();
}
void ApplicationState::setFileLoadedFlag(bool fileLoaded)
{
    fileLoadedCorrectly = fileLoaded;
    sendChangeMessage();
}
void ApplicationState::setLoadedFileName(juce::String loadedFileName) {
    //clion suggestion, not sure of how efficient it is
    fileName = std::move(loadedFileName);
    sendChangeMessage();
}


