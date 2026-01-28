#include "AudioState.h"


//===========Transport Source Functions=======================


bool AudioState::isPlaying() const
{
    return transportSource.isPlaying();
}

double AudioState::getCurrentPosition() const
{
    return transportSource.getCurrentPosition();
}

void   AudioState::setPosition(double seconds)
{
    transportSource.setPosition(seconds);
}
double AudioState::getTotalLength() const
{
    return transportSource.getTotalLength();
}





void AudioState::updateTransportSourceState()
{
    if (AudioState::isPlaying())
    {
        changePlaybackState(PlaybackState::Playing);
    }
    else if (!AudioState::isPlaying() && playbackState == PlaybackState::Pausing)
        changePlaybackState(PlaybackState::Paused);
    else if (!AudioState::isPlaying() && playbackState == PlaybackState::Stopping)
        changePlaybackState(PlaybackState::Stopped);
}





PlaybackState AudioState::getPlaybackState()
{
    return playbackState;
}

void AudioState::changePlaybackState(PlaybackState newPlaybackState)
{
    playbackState = newPlaybackState;
}