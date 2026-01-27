#include "AudioEngine.h"


bool restartRequested = false;

//! [prepareToPlay]
void AudioEngine::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
}
//! [prepareToPlay]

//! [getNextAudioBlock]
void AudioEngine::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (readerSource.get() == nullptr)
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }

    AudioEngine::transportSource.getNextAudioBlock (bufferToFill);
}
//! [getNextAudioBlock]

//! [releaseResources]
void AudioEngine::releaseResources()
{
    transportSource.releaseResources();
}


//=============================================================

//pass pointer variable called source to the function
//this function must be overriden, thus name cannot be named differently!
//this function essentially tells us something in JUCE happened, a state changed
//we then just check if it's our transportsource
/*
 We need this function because we command playback to begin in the buttons' functions,
 however, until JUCE begins actual playback we won't see that in this overriden function.
 Once we do, isPlaying will be true and then we set the state to the correct thing.
 */
void AudioEngine::changeListenerCallback (juce::ChangeBroadcaster* source)
{
        //input argument points to our transportSource
        if (source == &transportSource)
        {
            //update our state
            updateTransportSourceState();
            
            if (restartRequested && audioState.getPlaybackState() == PlaybackState::Stopped)
            {

                restartRequested = false;
                transportSource.setPosition(0.0);
                audioState.changePlaybackState(PlaybackState::Starting);
            }
        }
    
        //thumbnail
        if (source == &thumbnail)
        {
            thumbnailChanged();
        }
            
}

//updating our transport source state
void AudioEngine::updateTransportSourceState()
{
    if (transportSource.isPlaying())
    {
        audioState.changePlaybackState(PlaybackState::Playing);
    }
    else if (!transportSource.isPlaying() && audioState.getPlaybackState() == PlaybackState::Pausing)
        audioState.changePlaybackState(PlaybackState::Paused);
    else if (!transportSource.isPlaying() && audioState.getPlaybackState() == PlaybackState::Stopping)
        audioState.changePlaybackState(PlaybackState::Stopped);
}

//mainFileState = audioState.getPlaybackState()
//==============================Playback Functions=====================================


void restartPlayback()
{
    restartRequested = true;
    
    if(mainFileState == PlaybackState::Playing)
        changePlaybackState(PlaybackState::Stopping);
    else
    {
        //clearing flag since we may not service it afterwards.
        restartRequested = false;
        //need to start if we're not playing since this function handles both state transitions
        changePlaybackState(PlaybackState::Starting);
    }
        
}

void pausePlayback()
{
    changePlaybackState(PlaybackState::Pausing);
}

void stopPlayback()
{
    changePlaybackState(PlaybackState::Stopping);
}

void startPlayback()
{
    changePlaybackState(PlaybackState::Starting);
}


void AudioState::changePlaybackState(PlaybackState newPlaybackState)
{
    if (playbackState != newPlaybackState)
    {
        playbackState = newPlaybackState;
        
        switch (playbackState)
        {
            case PlaybackState::Stopped:

                //playButton.setEnabled(true);
               // pauseButton.setEnabled(false);
                //new playback position in seconds
                transportSource.setPosition(0.0);
                break;
                
            case PlaybackState::Stopping:
                //telling the transport source to stop
                transportSource.stop();
                break;
                
            case PlaybackState::Playing:
               // playButton.setEnabled(true);
               // pauseButton.setEnabled(true);
               // stopButton.setEnabled(true);
                break;
                
            case PlaybackState::Starting:
                transportSource.start();
                break;
                
            case PlaybackState::Pausing:
                transportSource.stop();
                break;
            case PlaybackState::Paused:
               // playButton.setEnabled(true);
               // pauseButton.setEnabled(false);
               // stopButton.setEnabled(true);
                break;
        }
        
        
    }
}
