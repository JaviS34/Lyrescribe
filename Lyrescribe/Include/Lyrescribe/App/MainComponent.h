#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <utility>

#include "Audio/AudioEngine.h"
#include "State/AppState.h"
#include "UI/PlaybackControls.h"
#include "UI/WaveformDisplay.h"
#include "Playback/AppController.h"
#include "UI/MenuComponent.h"

#include "TopBar.h"
#include "ThemeEditorWindow.h"

#include "Debug/FocusDebugger.h"



//must make our class definition inherit from the components we have
class MainComponent : public juce::Component,
                      public juce::Timer,
                      public juce::ApplicationCommandTarget,
                      juce::ValueTree::Listener,
                      public juce::ChangeListener //todo, there's a better way to do this.

{
public:
    //==============================================================================

    MainComponent() : thumbnailCache(5),

            //this value governs the resolution of the low quality view
                      thumbnail(1024, formatManager, thumbnailCache),
                      appState(),
                      audioEngine(thumbnail, formatManager),
                      appController(appState, audioEngine, appCommandManager),
                      playbackControls(appState, appController),
                      waveformDisplay(appState, appController, thumbnail),
                      mainMenuComponent(appController, appCommandManager) {


        appController.setDarkTheme();
        appController.addChangeListener(this);

        //file chooser
        addAndMakeVisible(&topBar);
        addAndMakeVisible(&playbackControls);
        addAndMakeVisible(&waveformDisplay);
        addChildComponent(&mainMenuComponent);



        //Open File Button
        addAndMakeVisible(topBar);

        topBar.onOpenFile([this] {
            appController.loadFile();
            repaint();
        });

        topBar.onLightTheme([this] {
            appController.setLightTheme();
            repaint();
        });

        topBar.onDarkTheme([this] {
            appController.setDarkTheme();
            repaint();
        });

        topBar.onThemePicker([this]() {
            auto theme = appState.getThemeSettings();
            if (themeWindow == nullptr)
                themeWindow = std::make_unique<ThemeEditorWindow>(theme);
            else {
                themeWindow->setVisible(true);
                themeWindow->toFront(true);
            }
        });

        //adding wav and aiff as well as the ones in Projucer setup
        formatManager.registerBasicFormats();

        setSize(800, 500);

        startTimerHz(165);

        appCommandManager.registerAllCommandsForTarget(this);
        appCommandManager.setFirstCommandTarget(this);

        addKeyListener(appCommandManager.getKeyMappings());
        setWantsKeyboardFocus(true);

    }

    ~MainComponent() override;

    // ApplicationCommandTarget overrides===========================================
    juce::ApplicationCommandTarget *getNextCommandTarget() override;

    void getAllCommands(juce::Array<juce::CommandID> &commands) override;

    void getCommandInfo(juce::CommandID commandID,
                        juce::ApplicationCommandInfo &result) override;

    bool perform(const juce::ApplicationCommandTarget::InvocationInfo &info) override;

    //==============================================================================
    void paint(juce::Graphics &g) override;

    void resized() override;

    void parentHierarchyChanged() override;

    void timerCallback() override;

    bool keyPressed(const juce::KeyPress &k) override;

    bool keyStateChanged(bool isKeyDown) override;

    //Open file Operation

    void closeFile();


    void changeListenerCallback(juce::ChangeBroadcaster *source) override {
        if (source == &appController) {
            DBG("Repainted via callback from app controller.");
			//TODO handle this repainting somewhere else.
			//this callback is only triggered when the file has been loaded.
            repaint();
        }
    }

private:

    //Audio visuals
    /**
     If statically allocated objects like this are used, it is important that the AudioThumbnailCache object
     is listed before the AudioThumbnail object since it is passed as an argument to the AudioThumbnail constructor.
     It is also important that the AudioFormatManager object [3] is listed before the AudioThumbnail object for the same reason.
     */
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache;
    /**
         The AudioThumbnail class is also a type of ChangeBroadcaster class.
         We can register as a listener for changes [6](in our MainContentComponent constructor).
         These changes will be when the AudioThumbnail object has changed such that we need to update our drawing of the waveform.
    */
    juce::AudioThumbnail thumbnail;
    // WATCH THE ORDER - stuff relies on each other
    juce::ApplicationCommandManager appCommandManager; // must precede AppController, which holds a reference to it
    AppState appState;                  // 1. Initialized first - State and update container
    AudioEngine audioEngine;            // 2. Uses thumbnail/formatManager
    AppController appController;        // 3. Uses appState & audioEngine
    PlaybackControls playbackControls;  // 4. Uses appState & appController
    WaveformDisplay waveformDisplay;    // 5. Uses appState & appController
    //TODO command manager is only for discrete things! not continuous presses or anything like that.

    //Commands are now obtained/stored in the menu component (for now)

    MenuComponent mainMenuComponent;

    TopBar topBar;


    //Bounds containers ====================================
    //TODO may need to initialize these to prevent unitialized variable issues

    //FocusDebugger focusDebugger;


    std::unique_ptr<ThemeEditorWindow> themeWindow;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)

};
