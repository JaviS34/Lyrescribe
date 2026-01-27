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

//simply wrapping function again
void AudioState::setSource(  juce::PositionableAudioSource * newSource,
                              int readAheadBufferSize,
                              juce::TimeSliceThread * readAheadThread,
                              double sourceSampleRateToCorrectFor,
                              int maxNumChannels)
{
    setSource(newSource,
              readAheadBufferSize,
              readAheadThread,
              sourceSampleRateToCorrectFor,
              maxNumChannels);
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


void AudioState::changePlaybackState(PlaybackState newPlaybackState)
{
    if (playbackState != newPlaybackState)
    {
        playbackState = newPlaybackState;
        
        switch (playbackState)
        {
            case PlaybackState::Stopped:

                playButton.setEnabled(true);
                pauseButton.setEnabled(false);
                //new playback position in seconds
                transportSource.setPosition(0.0);
                break;
                
            case PlaybackState::Stopping:
                //telling the transport source to stop
                transportSource.stop();
                break;
                
            case PlaybackState::Playing:
                playButton.setEnabled(true);
                pauseButton.setEnabled(true);
                stopButton.setEnabled(true);
                break;
                
            case PlaybackState::Starting:
                transportSource.start();
                break;
                
            case PlaybackState::Pausing:
                transportSource.stop();
                break;
            case PlaybackState::Paused:
                playButton.setEnabled(true);
                pauseButton.setEnabled(false);
                stopButton.setEnabled(true);
                break;
        }
        
        
    }
}


PlaybackState AudioState::getPlaybackState()
{
    return playbackState;
}
