#pragma once
#include "MainComponent.h"
#include "State/AudioState.h"


class AudioEngine :  public juce::AudioAppComponent, public juce::ChangeListener{
    
public:
    //receving references from MainComponent
    //this method gets called, takes a reference to the audio state
    AudioEngine(AudioState& state): audioState(state){}
    //! [prepareToPlay]
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    //! [getNextAudioBlock]
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    //! [releaseResources]
    void releaseResources() override;
    
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    double getCurrentPosition();


    void   setSource(juce::PositionableAudioSource * newSource,
                     int readAheadBufferSize,
                     juce::TimeSliceThread * readAheadThread,
                     double sourceSampleRateToCorrectFor,
                     int maxNumChannels);
    void requestRestart();
    void requestStart();
    void requestPause();
    void requestStop();
    

    
private:
    //reference to audio state from our main component
    AudioState& audioState;
    
    //initializing our transport source object. Allows manipulating playback state.
    /**
     * Allows manipulating the playback state
     */
    juce::AudioTransportSource transportSource;
    
    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    
    //the updating of the actual state
    void updateTransportSourceState();
    void changePlaybackState(PlaybackState newPlaybackState);


    //Playback operations
    void restartPlayback();
    void pausePlayback();
    void stopPlayback();
    void startPlayback();
    
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)

};
