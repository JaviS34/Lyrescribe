#include "MainComponent.h"

//==============================================================================

     MainComponent::~MainComponent(){
        // juce::LookAndFeel::setDefaultLookAndFeel (nullptr);

    // 2. Remove change listeners (prevent callbacks to destroyed object)
    //appState.removeChangeListener(this);

    // 3. Shutdown audio system (AudioAppComponent method)
    //    This is CRITICAL - must happen before audioEngine is destroyed
    //shutdownAudio();

    // 4. Everything else (appState, audioEngine, playbackControls)
    //    is destroyed automatically in reverse order of construction
}

juce::ApplicationCommandTarget * MainComponent::getNextCommandTarget() {
         return nullptr;//handling everything in main component for now, so we don't direct to the next one
}

void MainComponent::getAllCommands(juce::Array<juce::CommandID> &commands) {
         commands.add(togglePlayback);
}

void MainComponent::getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo &result) {

         if (commandID == togglePlayback){
             result.setInfo("Toggle Playback",
                            "Starts or stops playback",
                            "Transport",
                            0);
             result.addDefaultKeypress(juce::KeyPress::spaceKey, 0);
         }
}

bool MainComponent::perform(const juce::ApplicationCommandTarget::InvocationInfo &info) {
         if (info.commandID == togglePlayback){
             appController.togglePlayback();
             DBG("Performed");
             return true;
         }
         return false;
}

//==============================================================================


void MainComponent::paint (juce::Graphics& g){

    // (Our component is opaque, so we must completely fill the background with a solid colour)
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);
    g.setFont (juce::FontOptions (15.0f));//bottom txt size
    g.setColour (LyreGlobals::GENERAL_FONT_COLOR);
   // WaveformDisplay::drawContainer(g, fileInfoBounds, true);

    g.fillRoundedRectangle(fileInfoBounds.toFloat(), LyreGlobals::CORNER_ROUNDNESS);
    g.setColour(juce::Colours::white);
    /*
    //Font
    g.setColour(juce::Colours::black);
    g.setFont(juce::FontOptions(12.0f));
    g.drawFittedText(appState.fileName, fileInfoBounds.toNearestInt(), juce::Justification::bottomRight, 1);
    */
}

void MainComponent::resized(){
    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    int playbackControlsHeight = 50;
    // update their positions.
    auto bounds = getLocalBounds().reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y);

    //Playback controls bounds first
     playbackCtrlsBounds = bounds.removeFromBottom(playbackControlsHeight);
    //Open file button
     openFileBtnBounds = bounds.removeFromTop(40);
    // fileInfoBounds = bounds.removeFromTop(playbackControlsHeight).reduced(0,LyreGlobals::BORDER_DIST_Y);
    //Waveform 
     waveformBounds = bounds;


    //the area that will correspond to the controls

    playbackControls.setBounds(playbackCtrlsBounds/*.reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y)*/);
    openFileButton.setBounds(openFileBtnBounds/*.withWidth(bounds.getWidth()/2)*/);
    
    waveformDisplay.setBounds(waveformBounds);

    float aspect = float (getWidth()) / float (getHeight());
    float normAspect = juce::jlimit (0.0f, 1.0f, (aspect - 0.5f) / 2.0f);
}


void MainComponent::openBtnClicked(){
    
    chooser = std::make_unique<juce::FileChooser> ("Select a Wave file to play...",
                                                   juce::File{},
                                                   "*.wav,*.mp3");                     // [7]
    auto chooserFlags = juce::FileBrowserComponent::openMode
                        | juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc) {
        auto file = fc.getResult();
        //if valid file
        if (file != juce::File{}){
            appController.loadFile(file);
        }
    });
}

/*TODO fix the calls here. Move the handler call to the keystate changed, or remove
 *TODO the keystatechanged being passed down. It prevents keyPressed from firing somehow.
 */
bool MainComponent::keyPressed(const juce::KeyPress &k) {
    return appController.keyPressHandler(k);
}

bool MainComponent::keyStateChanged(bool isKeyDown) {
    if(
    juce::KeyPress::isKeyCurrentlyDown(playbackControls.getRewindKey()) ||
    juce::KeyPress::isKeyCurrentlyDown(playbackControls.getFastForwardKey())){
        return appController.keyStateChanged(true);
       // return playbackControls.keyStateChanged(true);
    }
    else{
        return appController.keyStateChanged(false);
        //return playbackControls.keyStateChanged(false);
    }
}

void MainComponent::timerCallback() {
    //repaint();
    focusDebugger.repaint();
         if (!this->hasKeyboardFocus(true) && this->isVisible()){
             this->grabKeyboardFocus();
         }
    //waveformDisplay.repaint();
   // playbackControls.repaint();


}


