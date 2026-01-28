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

double AudioEngine::getCurrentPosition()
{
    return transportSource.getCurrentPosition();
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




//mainFileState = audioState.getPlaybackState()
//==============================Playback Functions=====================================

//Playback Functions ======== Requests

//Public functions===========================
void AudioEngine::requestRestart()
{
    restartPlayback();
}
void AudioEngine::requestStart()
{
    startPlayback();
}
void AudioEngine::requestPause()
{
    pausePlayback();
}
void AudioEngine::requestStop(){
    stopPlayback();
}
//===========================================

//Private functions==========================
void AudioEngine::restartPlayback()
{
    restartRequested = true;
    
    if(audioState.getPlaybackState() == PlaybackState::Playing)
        changePlaybackState(PlaybackState::Stopping);
    else
    {
        //clearing flag since we may not service it afterwards.
        restartRequested = false;
        //need to start if we're not playing since this function handles both state transitions
        changePlaybackState(PlaybackState::Starting);
    }
        
}

void AudioEngine::pausePlayback()
{
    changePlaybackState(PlaybackState::Pausing);
}

void AudioEngine::stopPlayback()
{
    changePlaybackState(PlaybackState::Stopping);
}

void AudioEngine::startPlayback()
{
    changePlaybackState(PlaybackState::Starting);
}

void AudioEngine::changeListenerCallback (juce::ChangeBroadcaster* source) {
    //input argument points to our transportSource
    if (source == &transportSource) {
        //update our state
        updateTransportSourceState();

        if (restartRequested && audioState.getPlaybackState() == PlaybackState::Stopped) {

            restartRequested = false;
            transportSource.setPosition(0.0);
            changePlaybackState(PlaybackState::Starting);
        }
    }
}

//updating our transport source state after the request has been executed
    void AudioEngine::updateTransportSourceState()
    {
        if (transportSource.isPlaying())
        {
            changePlaybackState(PlaybackState::Playing);
        }
        else if (!transportSource.isPlaying() && audioState.getPlaybackState() == PlaybackState::Pausing)
            changePlaybackState(PlaybackState::Paused);
        else if (!transportSource.isPlaying() && audioState.getPlaybackState() == PlaybackState::Stopping)
            changePlaybackState(PlaybackState::Stopped);
    }



void AudioEngine::changePlaybackState(PlaybackState newPlaybackState)
{
    if (audioState.getPlaybackState() != newPlaybackState)
    {
        audioState.setPlaybackState(newPlaybackState);
        //switching our different play states
        switch (audioState.getPlaybackState())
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


//simply wrapping function again
void AudioEngine::setSource(  juce::PositionableAudioSource * newSource,
                             int readAheadBufferSize,
                             juce::TimeSliceThread * readAheadThread,
                             double sourceSampleRateToCorrectFor,
                             int maxNumChannels)
{
    transportSource.setSource(newSource,
              readAheadBufferSize,
              readAheadThread,
              sourceSampleRateToCorrectFor,
              maxNumChannels);
}