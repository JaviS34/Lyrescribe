#pragma once

#include <JuceHeader.h>


//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/

//must make our class definition inherit from the components we have
class MainComponent  : public juce::Component, juce::ChangeListener
    
{
public:
    //==============================================================================
    //constructor definitions don't use semicolons
    MainComponent();
    ~MainComponent() override;

    /*
    //! [prepareToPlay]
        void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override
        {
            transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
        }
    //! [prepareToPlay]

    //! [getNextAudioBlock]
        void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override
        {
            if (readerSource.get() == nullptr)
            {
                bufferToFill.clearActiveBufferRegion();
                return;
            }

            transportSource.getNextAudioBlock (bufferToFill);
        }
    //! [getNextAudioBlock]

    //! [releaseResources]
        void releaseResources() override
        {
            transportSource.releaseResources();
        }
    //! [releaseResources]
     */
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    
    
    //pass pointer variable called source to the function
    //this function must be overriden, thus name cannot be different!
    //this function essentially tells us something in JUCE happened, a state changed
    //we then just check if it's our transportsource
    /*
     We need this function because we command playback to begin in the buttons' functions,
     however, until JUCE begins actual playback we won't see that in this overriden function.
     Once we do, isPlaying will be true and then we set the state to the correct thing.
     */
    void changeListenerCallback (juce::ChangeBroadcaster* source) override
    {
            //input argument points to our transportSource
            if (source == &transportSource)
            {
                if (transportSource.isPlaying())
                {
                    changePlaybackState(Playing);
                }
                else if (restartedRequested)
                {
                    restartedRequested = false;
                    transportSource.setPosition(0.0);
                    changePlaybackState(Starting);
                }
                //if transport source is not playing
                else
                {
                    changePlaybackState(Stopped);
                }
            }
    }

private:
    //==============================================================================
    // Your private member variables go here...
    //juce::String currentSizeAsString = "Lyrescribe ";
    
    //creating an enum for the state of the audio file
    enum TransportState {
        //continous verb forms are requests, the others are	actual condition (except for playing)
        Starting,
        Playing,
        
        Paused,
        Pausing,
        
        Stopping,
        Stopped,
        
        Restarting
    };
    //creating enum for our buttons that are allowed to be pressed
    enum class UIActions {
        Play,
        Pause,
        Stop,
        Next,
        Previous,
        Forward,
        Rewind,
        OpenFile
    };
    
    bool restartedRequested = false;
    
    void restartPlayback(){
        restartedRequested = true;
        if(mainFileState == Playing)
            changePlaybackState(Stopping);
        else
            //need to start if we're not playing since this function handles both state transitions
            changePlaybackState(Starting);
    }
    
    //=================Button Functions=====================================
    void playPauseBtnClicked(){
        
        if (mainFileState == Stopped || mainFileState == Paused)
        {
            //if we're stopped or paused, restart playback
            
            changePlaybackState(Starting);
        }
        else if (mainFileState == Playing)
            //if we're playing, change state to pausing
            
            restartPlayback();
    }
    
    void playBtnClicked(){
        if (mainFileState == Stopped || mainFileState == Paused)
        {
            //if we're stopped or paused, restart playback
            changePlaybackState(Starting);
        }
        else if (mainFileState == Playing)
            //if we're playing, change state to pausing
            
            //NEED TO IMPLEMENT RESTARTING
            changePlaybackState(Restarting);
    }
    
    void stopBtnClicked()
    {
        if (mainFileState == Playing)
            changePlaybackState(Pausing);
        
        else if (mainFileState == Stopped)
            changePlaybackState(Stopping);
    }
    
    void pauseBtnClicked()
    {
        if (mainFileState == Playing)
            changePlaybackState(Pausing);
        
    }
    
    void openButtonClicked()
        {
            chooser = std::make_unique<juce::FileChooser> ("Select a Wave file to play...",
                                                           juce::File{},
                                                           "*.wav");                     // [7]
            auto chooserFlags = juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles;

            chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)     // [8]
            {
                auto file = fc.getResult();

                if (file != juce::File{})                                                // [9]
                {
                    auto* reader = formatManager.createReaderFor (file);                 // [10]

                    if (reader != nullptr)
                    {
                        auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);   // [11]
                        transportSource.setSource (newSource.get(), 0, nullptr, reader->sampleRate);       // [12]
                        playButton.setEnabled (true);                                                      // [13]
                        readerSource.reset (newSource.release());                                          // [14]
                    }
                }
            });
        }
    //Initializations
    
    //initializing our toggle playback button
    juce::ImageButton playPauseButton;
    juce::ImageButton stopButton;
    juce::ImageButton playButton;
    juce::ImageButton pauseButton;
    juce::TextButton openFileButton;
    
    
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    
    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    
    //initializing our transport source object. Allows manipulating playback state.
    /**
     * Allows manipulating the playback state
     */
    juce::AudioTransportSource transportSource;
    
    
    //instantiating our enum for our main file
    TransportState mainFileState;
    
    //file chooser
    std::unique_ptr<juce::FileChooser> chooser;
    
    
    
    //=================Playback Functions==========================
    
    void changePlaybackState(TransportState newState)
    {
        if (mainFileState != newState)
        {
            mainFileState = newState;
            switch (mainFileState)
            {
                case Stopped:

                    playButton.setEnabled(true);
                    pauseButton.setEnabled(false);
                    //new playback position in seconds
                    transportSource.setPosition(0.0);
                    break;
                    
                case Stopping:
                    //telling the transport source to stop
                    transportSource.stop();
                    break;
                    
                case Playing:
                    playButton.setEnabled(false);

                    pauseButton.setEnabled(true);
                    break;
                    
                case Starting:
                    transportSource.start();
                    break;
                    
                case Pausing:
                    transportSource.stop();
                    break;
                case Paused:

                    playButton.setEnabled(true);
                    pauseButton.setEnabled(false);
                    break;
                    
                case Restarting:
                    changePlaybackState(Stopping);
                    changePlaybackState(Starting);
                    break;
            }
            
        }
    }

    
    juce::String currentSizeAsString;
    int colorAsSize = 0xff000000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};
