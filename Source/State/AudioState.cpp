#include "AudioState.h"


//===========Transport Source Functions=======================

/**
 * Returns the current audio state contained in the AudioState object.
 * @return the
 */
PlaybackState AudioState::getPlaybackState()
{
    return playbackState;
}

void AudioState::changePlaybackState(PlaybackState newPlaybackState)
{
    playbackState = newPlaybackState;
    sendChangeMessage();
}
/**
 * Sets whether the audio engine should attempt to restart playback from the beginning.
 * @param restartFlag The value to set the flag to
 */
void AudioState::setRestartPlaybackFlag(bool restartFlag)
{
    restartRequested = restartFlag;
    sendChangeMessage();
}
void AudioState::setFileLoadedFlag(juce::String loadedFileName, bool fileLoaded)
{
    fileLoadedCorrectly = fileLoaded;
    fileName = loadedFileName;
    sendChangeMessage();
}


