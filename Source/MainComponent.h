#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "Audio/AudioEngine.h"
#include "State/AudioState.h"
#include "GUI/Components/PlaybackControls.h"
#include "GUI/Components/WaveformDisplay.h"

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/

//must make our class definition inherit from the components we have
class MainComponent  : public juce::Component
    
{
public:
    //==============================================================================
    
    MainComponent():    audioState(),
                        audioEngine(audioState),
                        playbackControls(audioState,audioEngine),
                        waveformDisplay(audioState,audioEngine)
                        {
                            
                            
        //file chooser
        addAndMakeVisible (&openFileButton);
        openFileButton.setButtonText ("Open Sound File...");
        openFileButton.onClick = [this] { openBtnClicked(); };
        openFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromString("0xff5769D9"));
        openFileButton.setOpaque(false);
        openFileButton.setEnabled(true);
        
        addAndMakeVisible(&playbackControls);
        addAndMakeVisible(&waveformDisplay);
        //float buttonOpacityOver = 0.8f;
        //float buttonOpacityDown = 0.5f;
        setSize(600,300);
}
    ~MainComponent() override;
     
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

    //void changeListenerCallback (juce::ChangeBroadcaster* source) override;
private:
    //==============================================================================
    // Your private member variables go here...
    
    //juce::String currentSizeAsString = "Lyrescribe ";
    
//TODO react to the file open button
    // CORRECT ORDER - matches initialization order
    AudioState audioState;              // 1. Initialized first
    AudioEngine audioEngine;            // 2. Uses audioState
    PlaybackControls playbackControls;  // 3. Uses audioState & audioEngine
    WaveformDisplay waveformDisplay;    // 4. Uses audioState & audioEngine

    juce::TextButton     openFileButton;
    void openBtnClicked();
    
    //file chooser
    std::unique_ptr<juce::FileChooser> chooser;

    //=================Playback Functions==========================
    
    juce::String currentSizeAsString;
    uint colorAsSize = 0xff000000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};
