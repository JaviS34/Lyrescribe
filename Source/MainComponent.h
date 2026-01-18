#pragma once

#include <JuceHeader.h>


//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class MainComponent  : public juce::Component
{
public:
    //==============================================================================
    //constructor definitions don't use semicolons
    MainComponent();
    ~MainComponent() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    //==============================================================================
    // Your private member variables go here...
    //juce::String currentSizeAsString = "Lyrescribe ";
    
    //creating an enum for the state of the audio file
    enum TransportState {
        Stopped,
        Starting,
        Playing,
        Stopping
    };
    
    void playBtnClicked(){
        juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                    "Play Button",
                                                    "Button Pressed.",
                                                    nullptr, // associated component
                                                    juce::ModalCallbackFunction::create ([this] (int result) {
                                                        // Code to run when the user dismisses the box
                                                        // 'result' will be 0 if the default "OK" button is used
                                                    }));

    }
    
    //Initializations
    
    //initializing our Button
    juce::ImageButton playButton;
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    //initializing our transport source object. Allows manipulating playback state.
    juce::AudioTransportSource transportSource;
    //instantiating our enum for our main file
    TransportState mainFileState;

    
    juce::String currentSizeAsString;
    int colorAsSize = 0xff000000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};
