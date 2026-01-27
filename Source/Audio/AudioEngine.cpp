#include "AudioEngine.h"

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
            std::cout << mainFileState;
            
            if (restartRequested && mainFileState == Stopped)
            {

                restartRequested = false;
                transportSource.setPosition(0.0);
                changePlaybackState(Starting);
            }
        }
    
        //thumbnail
        if (source == &thumbnail)
        {
            thumbnailChanged();
        }
            
}


