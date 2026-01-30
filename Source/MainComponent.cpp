#include "MainComponent.h"
#include "LyrescribeBinaryData.h"


//==============================================================================

     MainComponent::~MainComponent(){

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
    g.fillAll(juce::Colour::fromString("0xff595350"));


    /*
    //creating a rectangle named thumbnailBounds
    juce::Rectangle<int> thumbnailBounds (
        getX()+hpadding, //x position
        getY()+openFileButton.getBottom()+vpadding, //y position
        getWidth() - 2*hpadding, //width
        playButton.getBottom() - playButton.getHeight() - openFileButton.getBottom() - 2*vpadding ); //heigth
*/

    //background color
    //g.fillAll(juce::Colour::fromString("0xff000000"));
    g.setFont (juce::FontOptions (15.0f));//bottom txt size
    g.setColour (juce::Colours::white);

}

void MainComponent::resized()
{
    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    // update their positions.

    auto bounds = getLocalBounds().reduced(10);
    auto controlsArea  = bounds.removeFromBottom(80);
    openFileButton.setBounds(controlsArea.removeFromLeft(120).reduced(10));
    playbackControls.setBounds(controlsArea.reduced(10));
    waveformDisplay.setBounds(bounds.reduced(10));
    //weird color change
    //colorAsSize = 0xff000000 | ((int(float(getWidth())/(float(getParentWidth())/float(0x111))) << 3) | (int(float(getHeight())/(float(getParentWidth())/float(0x111))))<<6);
    //colorAsSize = 0xff000011;
    
    constexpr int maxW = 1512;
    constexpr int maxH = 982;

    uint8_t r = juce::jlimit (0, 255, (getWidth()  * 255) / maxW);
    uint8_t g = juce::jlimit (0, 255, (getHeight() * 255) / maxH);

    float aspect = float (getWidth()) / float (getHeight());
    float normAspect = juce::jlimit (0.0f, 1.0f, (aspect - 0.5f) / 2.0f);
    uint8_t b = uint8_t (normAspect * 255.0f);

    uint32_t rgb = (r << 16) | (g << 8) | b;

    
    //openFileButton.setBounds(bounds.removeFromLeft(100));
    //juce::Rectangle<int> playbackBounds(openFileButton.getRight()+5,0,getWidth()-openFileButton.getWidth(),getHeight()/2);
    //playbackControls.setBounds(playbackBounds);
    //juce::Rectangle<int> waveformBounds(openFileButton.getRight()+5,getHeight()/2,getWidth()-openFileButton.getWidth(),getHeight()/2);
    //waveformDisplay.setBounds(waveformBounds);



    float playBtnSize = getHeight()/8;
    float otherBtnsSize = getHeight()/10;
    float buttonMargin = 15.0;
    float openFileBtnWidth = getWidth()/3;
    int openFileBtnHeight = getHeight()/10;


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
            //TODO change this to be updated from state:


            //playButton.setEnabled (true);
        }
    });
}
