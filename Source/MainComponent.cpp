#include "MainComponent.h"

//==============================================================================

     MainComponent::~MainComponent(){
         juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    // 2. Remove change listeners (prevent callbacks to destroyed object)
    //audioState.removeChangeListener(this);

    // 3. Shutdown audio system (AudioAppComponent method)
    //    This is CRITICAL - must happen before audioEngine is destroyed
    //shutdownAudio();

    // 4. Everything else (audioState, audioEngine, playbackControls)
    //    is destroyed automatically in reverse order of construction
}
//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);
    g.setFont (juce::FontOptions (15.0f));//bottom txt size
    g.setColour (juce::Colours::white);
}

void MainComponent::resized()
{DBG ("PlaybackControls resized()");
    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    int playbackControlsHeight = 50;
    // update their positions.
    auto bounds = getLocalBounds().reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y);
    //Playback controls bounds first.
    auto playbackCtrlsBounds = bounds.removeFromBottom(playbackControlsHeight);
    auto openFileBtnBounds = bounds.removeFromTop(40).reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y/2);
    bounds = openFileBtnBounds;
    auto waveformBounds = bounds.reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y);
    bounds = waveformBounds;
    //the area that will correspond to the controls

    playbackControls.setBounds(playbackCtrlsBounds/*.reduced(LyreGlobals::BORDER_DIST_X,LyreGlobals::BORDER_DIST_Y)*/);
    openFileButton.setBounds(openFileBtnBounds/*.withWidth(bounds.getWidth()/2)*/);
    waveformDisplay.setBounds(waveformBounds);




    //weird color change
    //colorAsSize = 0xff000000 | ((int(float(getWidth())/(float(getParentWidth())/float(0x111))) << 3) | (int(float(getHeight())/(float(getParentWidth())/float(0x111))))<<6);
    //colorAsSize = 0xff000011;

    float aspect = float (getWidth()) / float (getHeight());
    float normAspect = juce::jlimit (0.0f, 1.0f, (aspect - 0.5f) / 2.0f);
}


void MainComponent::openBtnClicked()
{
    chooser = std::make_unique<juce::FileChooser> ("Select a Wave file to play...",
                                                   juce::File{},
                                                   "*.wav,*.mp3");                     // [7]
    auto chooserFlags = juce::FileBrowserComponent::openMode
                        | juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)     // [8]
    {
        auto file = fc.getResult();
        //if valid file
        if (file != juce::File{})                                                // [9]
        {
            audioEngine.loadFile(file);
        }
    });
}


bool MainComponent::keyPressed(const juce::KeyPress &k) {
    if (k.getTextCharacter() == ' '
        || k.getKeyCode() == juce::KeyPress::rightKey
        || k.getKeyCode() == juce::KeyPress::leftKey){
        return playbackControls.keyPressed(k);
    }
    return false;
}

void MainComponent::timerCallback() {
    waveformDisplay.repaint();
    playbackControls.repaint();

}