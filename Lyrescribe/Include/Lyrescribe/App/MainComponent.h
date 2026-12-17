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
#include "UI/PianoPanel.h"
#include "UI/PanelResizeHandle.h"
#include "Playback/AppController.h"
#include "UI/MenuComponent.h"

#include "TopBar.h"
#include "ThemeEditorWindow.h"
#include "NoteDetectionWindow.h"
#include "YouTubeImportWindow.h"

#include "Debug/FocusDebugger.h"



//must make our class definition inherit from the components we have
class MainComponent : public juce::Component,
                      public juce::ApplicationCommandTarget,
                      juce::ValueTree::Listener,
                      public juce::ChangeListener //todo, there's a better way to do this.

{
public:
    //==============================================================================

    MainComponent() : waveformPeaks(formatManager),
                      noteAnalyzer(formatManager),
                      appState(),
                      audioEngine(waveformPeaks, formatManager),
                      appController(appState, audioEngine, noteAnalyzer, appCommandManager),
                      playbackControls(appState, appController),
                      waveformDisplay(appState, appController, waveformPeaks),
                      pianoPanel(appState, appController),
                      mainMenuComponent(appController, appCommandManager) {


        appController.setDarkTheme();
        appController.addChangeListener(this);

        //file chooser
        addAndMakeVisible(&topBar);
        addAndMakeVisible(&playbackControls);
        addAndMakeVisible(&waveformDisplay);
        addChildComponent(&pianoPanel);
        pianoPanel.onOpenDetectionSettings = [this] { openNoteDetectionSettings(); };
        waveformDisplay.onOpenFromYouTube = [this] { openYouTubeImport(); };
        setUpResizeHandles();
        playbackControls.onPianoToggled = [this] { appController.setPianoVisible(!appController.getPianoVisible()); };
        addChildComponent(&mainMenuComponent);



        appState.addChangeListener(this);
        topBar.onFollowClicked = [this] {
            // Quick toggle between "follow cursor" and not following.
            appController.setFollowMode(appController.getFollowMode() == FollowMode::continuous
                                            ? FollowMode::off : FollowMode::continuous);
        };
        updateTopBar();

        //adding wav and aiff as well as the ones in Projucer setup
        formatManager.registerBasicFormats();

        setSize(800, 500);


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


    bool keyPressed(const juce::KeyPress &k) override;

    bool keyStateChanged(bool isKeyDown) override;

    //Open file Operation

    void closeFile();


    void changeListenerCallback(juce::ChangeBroadcaster *source) override {
        if (source == &appController || source == &appState) {
            updateTopBar();
            if (pianoPanel.isVisible() != appController.getPianoVisible() || pianoPanelHeight() != laidOutPianoHeight
                || appController.getControlsHeight() != laidOutControlsHeight) {
                pianoPanel.setVisible(appController.getPianoVisible());
                resized();
            }
            // Menu ticks (follow mode) and enabled states (close file) may have changed.
            appCommandManager.commandStatusChanged();
            repaint();
        }
    }

    void updateTopBar();
    void openThemeEditor();
    void openNoteDetectionSettings();
    void openYouTubeImport();

private:
    /** The piano panel's user-set height; it grows when the spectrum line is shown, so the keys keep their size. */
    int spectrumExtraHeight() const {
        return appController.getNoteAnalysisSettings().showSpectrumLine ? LyreGlobals::PIANO_SPECTRUM_HEIGHT + 3 : 0;
    }
    int pianoPanelHeight() const { return appController.getPianoPanelHeight() + spectrumExtraHeight(); }
    void setUpResizeHandles();
    int laidOutPianoHeight = 0;
    int laidOutControlsHeight = 0;
    int resizeDragStartHeight = 0;

    //Audio visuals
    //initializing format manager. Allows reading different audio file types. Must precede waveformPeaks.
    juce::AudioFormatManager formatManager;
    // Multi-resolution peak data the waveform and overview draw from (replaces AudioThumbnail).
    WaveformPeaks waveformPeaks;
    // Note detection for the piano keyboard; reads the file on its own thread. Must precede AppController.
    NoteAnalyzer noteAnalyzer;
    // Downloads YouTube audio into the cache (own thread). Must outlive youTubeWindow.
    YouTubeImporter youTubeImporter;
    // WATCH THE ORDER - stuff relies on each other
    juce::ApplicationCommandManager appCommandManager; // must precede AppController, which holds a reference to it
    AppState appState;                  // 1. Initialized first - State and update container
    AudioEngine audioEngine;            // 2. Uses waveformPeaks/formatManager
    AppController appController;        // 3. Uses appState & audioEngine
    PlaybackControls playbackControls;  // 4. Uses appState & appController
    WaveformDisplay waveformDisplay;    // 5. Uses appState & appController
    PianoPanel pianoPanel;              // 6. Uses appState & appController (toggleable)
    PanelResizeHandle pianoResizeHandle;    // drag the gap above the piano / controls to resize them
    PanelResizeHandle controlsResizeHandle;
    //TODO command manager is only for discrete things! not continuous presses or anything like that.

    //Commands are now obtained/stored in the menu component (for now)

    MenuComponent mainMenuComponent;

    TopBar topBar;


    //Bounds containers ====================================
    //TODO may need to initialize these to prevent unitialized variable issues

    //FocusDebugger focusDebugger;


    std::unique_ptr<ThemeEditorWindow> themeWindow;
    std::unique_ptr<NoteDetectionWindow> noteDetectionWindow;
    std::unique_ptr<YouTubeImportWindow> youTubeWindow;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)

};
