#include "AudioState.h"


//===========Transport Source Functions=======================

PlaybackState AudioState::getPlaybackState()
{
    return playbackState;
}

void AudioState::changePlaybackState(PlaybackState newPlaybackState)
{
    playbackState = newPlaybackState;
    sendChangeMessage();
}

void AudioState::setRestartPlaybackFlag(bool restartFlag)
{
    restartRequested = restartFlag;
    sendChangeMessage();
}
void AudioState::setFileLoadedFlag(bool fileLoaded)
{
    fileLoadedCorrectly = fileLoaded;
    sendChangeMessage();
}
