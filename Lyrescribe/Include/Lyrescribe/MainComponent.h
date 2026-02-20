#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
//#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
//#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "AudioEngine.h"
#include "ApplicationState.h"
#include "PlaybackControls.h"
#include "WaveformDisplay.h"
#include "CustomLookAndFeel.h"
#include "AppController.h"
#include "MenuComponent.h"

#include "FocusDebugger.h"



//must make our class definition inherit from the components we have
class MainComponent  : public juce::Component, public juce::Timer, public juce::ApplicationCommandTarget
    
{
public:
    //==============================================================================
    
    MainComponent():    thumbnailCache(5),
                        //this value governs the resolution of the low quality view
                        thumbnail(1024,formatManager,thumbnailCache),
                        //this must be first since it's an argument to the following
                        audioEngine(appState, thumbnail, formatManager),
                        appController(appState,audioEngine, appCommandManager),
                        playbackControls(appState,appController),
                        waveformDisplay(appState,appController,thumbnail)
                        {

        

        //setting our custom look and feel
        juce::LookAndFeel::setDefaultLookAndFeel(&customLookAndFeel);
        //juce::LookAndFeel_V4::setDefaultLookAndFeel(&customLookAndFeel);

        //file chooser
        addAndMakeVisible (&openFileButton);
        addAndMakeVisible(&playbackControls);
        addAndMakeVisible(&waveformDisplay);
        addAndMakeVisible(&focusDebugger);
        addAndMakeVisible(&mainMenuComponent);
       

        //Open File Button
        //openFileButton.setLookAndFeel(&customLookAndFeel);
        openFileButton.setButtonText ("Open Sound File...");
        openFileButton.onClick = [this] { openBtnClicked(); };
        //don't need the bottom one now since we're defining it globally, though we can override it still like below
        //openFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromString("0xff5769D9"));
        openFileButton.setOpaque(false);
        openFileButton.setEnabled(true);

        //adding wav and aiff as well as the ones in Projucer setup
        formatManager.registerBasicFormats();

        //float buttonOpacityOver = 0.8f;
        //float buttonOpacityDown = 0.5f;
        setSize(800,500);

        startTimerHz(165);
        appCommandManager.setFirstCommandTarget(this);

        //addKeyListener(appCommandManager.getKeyMappings());//directing all keyboard presses to our manager

}
    ~MainComponent() override;

    // ApplicationCommandTarget overrides===========================================
    juce::ApplicationCommandTarget* getNextCommandTarget() override;
    void                            getAllCommands(juce::Array<juce::CommandID>& commands) override;
    void                            getCommandInfo(juce::CommandID commandID,
                                                   juce::ApplicationCommandInfo& result) override;
    bool                            perform(const juce::ApplicationCommandTarget::InvocationInfo& info) override;
     
    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    bool keyPressed(const juce::KeyPress &k) override;
    bool keyStateChanged(bool isKeyDown) override;

    //unused at the moment
    //void changeListenerCallback (juce::ChangeBroadcaster* source) override;
private:

    //Audio visuals
    /**
     If statically allocated objects like this are used, it is important that the AudioThumbnailCache object
     is listed before the AudioThumbnail object since it is passed as an argument to the AudioThumbnail constructor.
     It is also important that the AudioFormatManager object [3] is listed before the AudioThumbnail object for the same reason.
     */
    juce::AudioThumbnailCache thumbnailCache;
    /**
         The AudioThumbnail class is also a type of ChangeBroadcaster class.
         We can register as a listener for changes [6](in our MainContentComponent constructor).
         These changes will be when the AudioThumbnail object has changed such that we need to update our drawing of the waveform.
    */
    juce::AudioThumbnail thumbnail;
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    // WATCH THE ORDER - stuff relies on each other
    ApplicationState appState;              // 1. Initialized first - State and update container
    AudioEngine audioEngine;            // 2. Uses appState
    AppController appController;        //
    PlaybackControls playbackControls;  // 3. Uses appState & audioEngine
    WaveformDisplay waveformDisplay;    // 4. Uses appState & audioEngine
    juce::ApplicationCommandManager appCommandManager; //This should give us a way to handle the commands.
    //TODO command manager is only for discrete things! not continuous presses or anything like that.
    //TODO think stuff like cmd+s, etc.

    enum CommandIDs//TODO is this something that gets passed to the overridden function from JUCE?
    {
        togglePlayback = 0x2000 //the 2000 is to avoid reserved values that reside at lower numbers.
    };

    //OpenFile Button
    juce::TextButton openFileButton;
    //Open file Operation
    void openBtnClicked();

    MenuComponent mainMenuComponent;
    
    //File chooser
    std::unique_ptr<juce::FileChooser> chooser;
    CustomLookAndFeel customLookAndFeel;

    //Bounds containers ====================================
    //TODO may need to initialize these to prevent unitialized variable issues
    juce::Rectangle<int> playbackCtrlsBounds;
    juce::Rectangle<int> openFileBtnBounds;
    juce::Rectangle<int> fileInfoBounds;
    juce::Rectangle<int> waveformBounds;
    FocusDebugger focusDebugger;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};





