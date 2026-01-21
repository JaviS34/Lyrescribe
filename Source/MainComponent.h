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

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    //pass pointer variable called source to the function
    //this function must be overriden, thus name cannot be different!
    //this function essentially tells us something in JUCE happened, a state changed
    //we then just check if it's our transportsource
    void changeListenerCallback (juce::ChangeBroadcaster* source) override
    {
            //input argument points to our transportSource
            if (source == &transportSource)
            {
                if (transportSource.isPlaying())
                {
                    changePlaybackState(Playing)
                }
                    
            }
    }

private:
    //==============================================================================
    // Your private member variables go here...
    //juce::String currentSizeAsString = "Lyrescribe ";
    
    //creating an enum for the state of the audio file
    enum TransportState {
        Starting,
        Playing,
        Paused,
        Pausing,
        Stopping,
        Stopped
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
    
    void playBtnClicked(){
        changePlaybackState(<#TransportState currentState#>, <#UIActions actionRequested#>)
    }
    
    //Initializations
    
    //initializing our toggle playback button
    juce::ImageButton playPauseButton;
    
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
    
    
    //=================Playback Functions==========================
    
    void changePlaybackState(TransportState currentState, UIActions actionRequested)
    {
        if (mainFileState != newState)
        {
            mainFileState = newState;
            
        }
    }

    
    juce::String currentSizeAsString;
    int colorAsSize = 0xff000000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};
