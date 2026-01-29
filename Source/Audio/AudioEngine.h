#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "State/AudioState.h"


//AudioEngine listens to changes in state only. One direct call to restart from playback buttons.
class AudioEngine :  public  juce::AudioAppComponent,
                     private juce::Timer,
                     private juce::ChangeListener
{
    
public:
    //receiving references from MainComponent
    //this method gets called, takes a reference to the audio state
    AudioEngine(AudioState& state):
            audioState(state),
            //this must be first since it's an argument to the following
            thumbnailCache(5),
            //this value governs the resolution of the low quality view
            thumbnail(1024,formatManager,thumbnailCache)
            {
        /**
         The AudioThumbnail class is also a type of ChangeBroadcaster class.
         We can register as a listener for changes [6](in our MainContentComponent constructor).
         These changes will be when the AudioThumbnail object has changed such that we need to update our drawing of the waveform.
         */
                //TODO CHECK THAT THESE ACTUALLY ARE NOT NEEDED
      //  thumbnail.addChangeListener(this);
       // audioState.addChangeListener(this);
        //0 audio inputs, 2 audio outputs
        setAudioChannels(0,2);

        //passing our Component object as a listener to respond
        //the class constructor must inherit from change listener for this to work
        transportSource.addChangeListener (this);
            //adding wav and aiff as well as the ones in projucer setup
        formatManager.registerBasicFormats();
//TODO THIS TIMER MAY NOT BE NEEDED
        startTimer(40);
    }

    //destructor for removing listener
    ~AudioEngine() override{
        //audioState.removeChangeListener(this);
        //thumbnail.removeChangeListener(this);
        transportSource.removeChangeListener(this);
        shutdownAudio();
    }
    //! [prepareToPlay]
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    //! [getNextAudioBlock]
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    //! [releaseResources]
    void releaseResources() override;

    double getCurrentPosition();

    /*
    void   setSource(juce::PositionableAudioSource * newSource,
                     int readAheadBufferSize,
                     juce::TimeSliceThread * readAheadThread,
                     double sourceSampleRateToCorrectFor,
                     int maxNumChannels);
                     */
    void loadFile(const juce::File& file);

    void requestRestart();
    void requestStart();
    void requestPause();
    void requestStop();

    //return
    juce::AudioThumbnail& getThumbnail() { return thumbnail; }
    const juce::AudioThumbnail& getThumbnail() const { return thumbnail; }

    
private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    
    void updateTransportSourceState();
    void changePlaybackState(PlaybackState newPlaybackState);
    void thumbnailChanged();

    //Playback operations
    void restartPlayback();
    void pausePlayback();
    void stopPlayback();
    void startPlayback();
    
    //reference to audio state from our main component
    AudioState& audioState;
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    //audio visuals
    /**
     If statically allocated objects like this are used, it is important that the AudioThumbnailCache object
     is listed before the AudioThumbnail object since it is passed as an argument to the AudioThumbnail constructor.
     It is also important that the AudioFormatManager object [3] is listed before the AudioThumbnail object for the same reason.
     */
    juce::AudioThumbnailCache thumbnailCache;
    juce::AudioThumbnail thumbnail;
    
    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    
    //initializing our transport source object. Allows manipulating playback state.
    /**
     * Allows manipulating the playback state
     */
    juce::AudioTransportSource transportSource;
    
    //the updating of the actual state
   
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)

};
