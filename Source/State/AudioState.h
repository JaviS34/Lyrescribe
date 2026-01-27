#pragma once
#include "MainComponent.h"


//creating an enum for the state of the audio file
enum class PlaybackState {
    //continous verb forms are requests, the others are    actual condition (except for playing)
    
    Starting,   //request
    Playing,    //actual state
    
    Pausing,    //request
    Paused,     //actual state

    Stopping,   //request
    Stopped,    //actual state
};


class AudioState: public juce::ChangeListener
{
public:
    AudioState();
    
    //handling callbacks
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    
    
    //Audio Transport Wrapper Functions
    double getCurrentPosition() const; //const means it won't modify position
    void   setPosition(double seconds);
    double getTotalLength() const;
    bool   isPlaying() const;
    void   setSource(juce::PositionableAudioSource * newSource,
                     int readAheadBufferSize,
                     juce::TimeSliceThread * readAheadThread,
                     double sourceSampleRateToCorrectFor,
                     int maxNumChannels);
    PlaybackState getPlaybackState();
    
private:
    void updateTransportSourceState();
    void changePlaybackState(PlaybackState newPlaybackState);
    
    //instantiating our enum for our main file with stopped
    PlaybackState playbackState{PlaybackState::Stopped};
    
    //initializing our transport source object. Allows manipulating playback state.
    /**
     * Allows manipulating the playback state
     */
    juce::AudioTransportSource transportSource;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioState)
    
}
