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

#include <utility>

#include "AudioEngine.h"
#include "AppSettings.h"
#include "PlaybackControls.h"
#include "WaveformDisplay.h"
#include "CustomLookAndFeel.h"
#include "AppController.h"
#include "MenuComponent.h"

#include "FocusDebugger.h"

class RulerComponent : public juce::Component, public juce::ChangeListener {
public:
    RulerComponent(AppController& controller):
                        appController(controller){
        appController.addChangeListener(this);
    }
    ~RulerComponent() override{
        appController.removeChangeListener(this);
    }
    /**
     * enum class to determine how the ruler is subdivided.
     */
    enum class RulerUnitType{
        seconds,
        bars
    };

    /**Sets the ruler unit type to use for the ruler
     * @param rulerUnitType_ the ruler unit type to set to.
     */
    void setRulerType(RulerUnitType rulerUnitType_){rulerUnitType = rulerUnitType_;}

    /**Sets the left and right endpoints of the ruler. Will only take effect if the
     * unit type is set to seconds.
     * @param leftEndpoint  the left (starting) endpoint of the ruler in seconds.
     * @param rightEndpoint the right endpoint of the ruler in seconds.
     */
    void setEndpoints(double leftEndpoint, double rightEndpoint) {
        //function call will do nothing if not in seconds mode.
        if (rulerUnitType != RulerUnitType::seconds) return;
    }

    void paint(juce::Graphics &g) override {
        if(!fileLoaded){
            g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);
            g.drawFittedText("File Not Loaded", getLocalBounds(),juce::Justification::centred,1);

        }
        else{
            g.drawFittedText("File Loaded", getLocalBounds(),juce::Justification::centred,1);

        }

    }
    void resized() override {

    }

private:
    void changeListenerCallback(juce::ChangeBroadcaster *source) override{
        if (source == &appController) {
            std::cout << "change seen on ruler component";
            fileLoaded = appController.getLoadedFileFlag();
            repaint();
        }
    }
    /**
     * The type of divisions to display in the ruler.
     */
    RulerUnitType rulerUnitType {RulerUnitType::seconds};

    double rulerLeftEndpoint    = -1.0;
    double rulerRulerEndpoint   = -1.0;
    bool   fileLoaded           = false;

    AppController& appController;

};

class TopBar : public juce::Component {
public:
    TopBar() {
        addAndMakeVisible(fileInfo);
        addAndMakeVisible(openFileButton);
        addAndMakeVisible(lightTheme);
        addAndMakeVisible(darkTheme);
        addAndMakeVisible(themePicker);

        openFileButton.setButtonText("Open Sound File...");
        lightTheme.setButtonText("Light Theme");
        darkTheme.setButtonText("Dark Theme");
        themePicker.setButtonText("Theme Picker");

        fileInfo.setText("No file loaded", juce::dontSendNotification);
        fileInfo.setJustificationType(juce::Justification::centred);
    }

    void resized() override {
        juce::Grid grid;
        using Track = juce::Grid::TrackInfo;
        using Px = juce::Grid::Px;
        using Fr = juce::Grid::Fr;

        grid.templateColumns = {
                Track(Fr(4)),   // file info expands
                Track(Fr(2)),
                Track(Fr(1)),
                Track(Fr(1)),
                Track(Fr(1))
        };

        grid.templateRows = {Track(Fr(1))};

        grid.items = {
                juce::GridItem(fileInfo),
                juce::GridItem(openFileButton),
                juce::GridItem(lightTheme),
                juce::GridItem(darkTheme),
                juce::GridItem(themePicker)
        };

        grid.performLayout(getLocalBounds().reduced(5));
    }

    // === Public API (this is the only way MainComponent talks to it) ===

    void setFileInfoText(const juce::String &text) {
        fileInfo.setText(text, juce::dontSendNotification);
    }

    void onOpenFile(std::function<void()> fn) {
        openFileButton.onClick = std::move(fn);
    }

    void onLightTheme(std::function<void()> fn) {
        lightTheme.onClick = std::move(fn);
    }

    void onDarkTheme(std::function<void()> fn) {
        darkTheme.onClick = std::move(fn);
    }

    void onThemePicker(std::function<void()> fn) {
        themePicker.onClick = std::move(fn);
    }

private:
    juce::Label fileInfo;
    juce::TextButton openFileButton;
    juce::TextButton lightTheme;
    juce::TextButton darkTheme;
    juce::TextButton themePicker;
};

class ThemeEditorComponent
        : public juce::Component,
          public juce::ChangeListener {
public:
    ThemeEditorComponent(ThemeSettings &t)
            : theme(t) {
        addAndMakeVisible(primaryPicker);
        addAndMakeVisible(backgroundPicker);
        addAndMakeVisible(accentPicker);

        // Initial values
        primaryPicker.setCurrentColour(theme.getPlayhead());
        backgroundPicker.setCurrentColour(theme.getWaveformBackground());
        accentPicker.setCurrentColour(theme.getWaveform());

        // Register listeners
        primaryPicker.addChangeListener(this);
        backgroundPicker.addChangeListener(this);
        accentPicker.addChangeListener(this);
    }

    ~ThemeEditorComponent() override {
        primaryPicker.removeChangeListener(this);
        backgroundPicker.removeChangeListener(this);
        accentPicker.removeChangeListener(this);
    }

    void changeListenerCallback(juce::ChangeBroadcaster *source) override {
        if (source == &primaryPicker)
            theme.setPlayhead(primaryPicker.getCurrentColour());

        else if (source == &backgroundPicker)
            theme.setWaveformBackground(backgroundPicker.getCurrentColour());

        else if (source == &accentPicker)
            theme.setWaveform(accentPicker.getCurrentColour());
    }

    void resized() override {
        auto area = getLocalBounds().reduced(10);
        auto height = area.getHeight() / 3;

        primaryPicker.setBounds(area.removeFromTop(height));
        backgroundPicker.setBounds(area.removeFromTop(height));
        accentPicker.setBounds(area);
    }

private:
    ThemeSettings &theme;

    juce::ColourSelector primaryPicker;
    juce::ColourSelector backgroundPicker;
    juce::ColourSelector accentPicker;
};

class ThemeEditorWindow : public juce::DocumentWindow {
public:
    ThemeEditorWindow(ThemeSettings &theme)
            : DocumentWindow("Theme Editor",
                             juce::Colours::darkgrey,
                             DocumentWindow::allButtons) {
        setUsingNativeTitleBar(true);
        setResizable(true, true);

        setContentOwned(new ThemeEditorComponent(theme), true);

        centreWithSize(400, 600);
        setVisible(true);
    }

    void closeButtonPressed() override {
        setVisible(false); // or delete if you prefer
    }
};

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
                      appSettings(),
            //this must be first since it's an argument to the following
                      audioEngine(appSettings, thumbnail, formatManager),
                      appController(appSettings, audioEngine, appCommandManager),
                      rulerComponent(appController),
                      playbackControls(appSettings, appController),
                      waveformDisplay(appSettings, appController, thumbnail),
                      mainMenuComponent(appController, appCommandManager) {


        appController.setDarkTheme();
        appController.addChangeListener(this);
        //ThemeManager::getInstance().loadSavedTheme();
        //setting our custom look and feel
        //juce::LookAndFeel::setDefaultLookAndFeel(&customLookAndFeel);
        //juce::LookAndFeel_V4::setDefaultLookAndFeel(&customLookAndFeel);

        //file chooser
        addAndMakeVisible(&topBar);
        addAndMakeVisible(&rulerComponent);
        //addAndMakeVisible(&lightTheme);
        //addAndMakeVisible(&darkTheme);
        addAndMakeVisible(&playbackControls);
        addAndMakeVisible(&waveformDisplay);
        //addAndMakeVisible(&focusDebugger);
        addChildComponent(&mainMenuComponent);



        //Open File Button

        //don't need the bottom one now since we're defining it globally, though we can override it still like below
        //openFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromString("0xff5769D9"));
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
            auto theme = appSettings.getThemeSettings();
            if (themeWindow == nullptr)
                themeWindow = std::make_unique<ThemeEditorWindow>(theme);
            else {
                themeWindow->setVisible(true);
                themeWindow->toFront(true);
            }
        });

        //adding wav and aiff as well as the ones in Projucer setup
        formatManager.registerBasicFormats();

        //float buttonOpacityOver = 0.8f;
        //float buttonOpacityDown = 0.5f;
        setSize(800, 500);

        startTimerHz(165);
        //appCommandManager.setFirstCommandTarget(this);

        appCommandManager.registerAllCommandsForTarget(this);
        appCommandManager.setFirstCommandTarget(this);

        addKeyListener(appCommandManager.getKeyMappings());
        setWantsKeyboardFocus(true);

        //appCommandManager.registerAllCommandsForTarget(this);
        //addKeyListener(appCommandManager.getKeyMappings());//directing all keyboard presses to our manager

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



    //unused at the moment
    //void changeListenerCallback (juce::ChangeBroadcaster* source) override;
private:


    //CustomLookAndFeel customLookAndFeel;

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
    AppSettings appSettings;              // 1. Initialized first - State and update container
    AudioEngine audioEngine;            // 2. Uses appSettings
    AppController appController;        //
    RulerComponent rulerComponent;
    PlaybackControls playbackControls;  // 3. Uses appSettings & audioEngine
    WaveformDisplay waveformDisplay;    // 4. Uses appSettings & audioEngine
    juce::ApplicationCommandManager appCommandManager; //This should give us a way to handle the commands.
    //TODO command manager is only for discrete things! not continuous presses or anything like that.

    //Commands are now obtained/stored in the menu component (for now)

    //OpenFile Button

    MenuComponent mainMenuComponent;

    TopBar topBar;


    //Bounds containers ====================================
    //TODO may need to initialize these to prevent unitialized variable issues

    //FocusDebugger focusDebugger;


    std::unique_ptr<ThemeEditorWindow> themeWindow;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)

};







