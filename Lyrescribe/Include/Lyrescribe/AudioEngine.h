#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "ApplicationState.h"


//AudioEngine listens to changes in state only. One direct call to restart from playback buttons.
/**
 * This class just wraps around JUCE's audio processing.
 * The AppState reference is read only to provide safety checks.
 * This can potentially be removed in the future.
 */
class AudioEngine :  public  juce::AudioAppComponent,
                     //private juce::Timer,
                     private juce::ChangeListener,
                     public juce::ChangeBroadcaster
{

public:
    //receiving references from MainComponent
    //this method gets called, takes a reference to the audio state
    explicit AudioEngine(const ApplicationState& state, juce::AudioThumbnail& thumbnailIn, juce::AudioFormatManager& formatManagerIn):
            appState(state),
            thumbnail(thumbnailIn),
            formatManager(formatManagerIn)
            {
        //We don't need to subscribe to appState changes since the only place we write appState is through AudioEngine
        //  thumbnail.addChangeListener(this);
       // appState.addChangeListener(this);
        //0 audio inputs, 2 audio outputs
        setAudioChannels(0,2);

        //passing our Component object as a listener to respond
        //the class constructor must inherit from change listener for this to work
        transportSource.addChangeListener (this);
        transportSource.setGain(1);
       //requestVolume(1);

        //TODO THIS TIMER MAY NOT BE NEEDED
        //startTimer(40);
    }

    //destructor for removing listener
    ~AudioEngine() override{
        //appState.removeChangeListener(this);
        //thumbnail.removeChangeListener(this);
        transportSource.removeChangeListener(this);
        shutdownAudio();
    }
    //! [prepareToPlay]
    void prepareToPlay      (int samplesPerBlockExpected, double sampleRate) override;
    //! [getNextAudioBlock]
    void getNextAudioBlock  (const juce::AudioSourceChannelInfo& bufferToFill) override;
    //! [releaseResources]
    void releaseResources() override;


    double getFileLengthInSeconds() const {return fileLengthInSeconds;}
    juce::String getFileName() const {return fileName;}

    bool requestPlaybackPosition(double time);

    /*
    void   setSource(juce::PositionableAudioSource * newSource,
                     int readAheadBufferSize,
                     juce::TimeSliceThread * readAheadThread,
                     double sourceSampleRateToCorrectFor,
                     int maxNumChannels);
                     */
    /**
     * @param file the file to load
     * @return Returns true if the file was loaded correctly.
     */
    bool loadFile(const juce::File& file);

    void requestStart();
    void requestStop();

    void requestVolume          (double requestedVolume);
    void requestPositionShift   (double secondsToRewind);

    bool isPlaying() const { return playing; }
    double getCurrentPosition() const;

    //retur TODO remove or relocate!!!!!!1
    //juce::AudioFormatManager& getFormatManager() { return formatManager; }
    //const juce::AudioThumbnail& getThumbnail() const { return thumbnail; }

    
private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    //void timerCallback() override;
    
    void updateTransportSourceState();
    void rrequestPlaybackState(PlaybackState newPlaybackState);
    //void thumbnailChanged();

    //Playback operations
    void stopPlayback();
    void startPlayback();
    
    //Reference to audio state from our main component. Read only.
    const ApplicationState&     appState;
    juce::AudioThumbnail&       thumbnail;
    juce::AudioFormatManager&   formatManager;

    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    
    //initializing our transport source object. Allows manipulating playback state.
    /**
     * Allows manipulating the playback state
     */
    juce::AudioTransportSource transportSource;

    // TODO address this later in a better spot

    double fileLengthInSeconds = 0.0;
    juce::String fileName = "";
    std::atomic<bool> playing { false };
    double currentPosition = 0.0;
   
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)

};
