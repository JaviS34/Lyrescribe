#include "MainComponent.h"
#include "LyrescribeBinaryData.h"


//==============================================================================
MainComponent::MainComponent(): audioEngine(audioState),
                                playbackControls(audioState,audioEngine),
                                //this must be first since it's an argument to the following
                                thumbnailCache (5),
                                //this value governs the resolution of the low quality view
                                thumbnail (1024, formatManager, thumbnailCache)
                                
    {
        //initial main component size
        setSize(600,300);
    
        //waveform setup
        
    
        playBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButton_svg, Lyrescribe::BinaryData::playButton_svgSize);
        playBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButtonLight_svg, Lyrescribe::BinaryData::playButtonLight_svgSize);
        playBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButtonDark_svg, Lyrescribe::BinaryData::playButtonDark_svgSize);
        
        pauseBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButton_svg,Lyrescribe::BinaryData::pauseButton_svgSize);
        pauseBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButtonLight_svg,Lyrescribe::BinaryData::pauseButtonLight_svgSize);
        pauseBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButtonDark_svg,Lyrescribe::BinaryData::pauseButtonDark_svgSize);
        
    
        stopBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButton_svg,Lyrescribe::BinaryData::stopButton_svgSize);
        stopBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButtonLight_svg,Lyrescribe::BinaryData::stopButtonLight_svgSize);
        stopBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButtonDark_svg,Lyrescribe::BinaryData::stopButtonDark_svgSize);
        

        addAndMakeVisible(&playButton);
    
        //binding our button to the function upon click
        //accessible now that we've added the reference in add and make visible
        /*
        Creating lambda function object. Will assign to data member onClick, meaning it can change dynamically
        onClick belongs to the button and will be overwritten with the lambda.
        Only one callback can exist at a time.
        [this] is a lambda capture list, it defines what the function can access.
        We make playBtnClicked function to be what happens when
        whoever "this" points to executes onClick.
        "this" being our button in this case
         */
        playButton.onClick = [this] {playBtnClicked();};
        playButton.setEnabled(false);
        
        //same process for stop button
        addAndMakeVisible(&stopButton);
        stopButton.onClick = [this] {stopBtnClicked();};
        stopButton.setEnabled(false);
        
        addAndMakeVisible(&pauseButton);
        pauseButton.onClick = [this] {pauseBtnClicked();};
        pauseButton.setEnabled(false);
        
        //file chooser
        addAndMakeVisible (&openFileButton);
        openFileButton.setButtonText ("Open Sound File...");
        openFileButton.onClick = [this] { openButtonClicked(); };
        openFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromString("0xff5769D9"));
        openFileButton.setOpaque(false);
        openFileButton.setEnabled(true);
        
        //float buttonOpacityOver = 0.8f;
        //float buttonOpacityDown = 0.5f;
        
        
        
        playButton.setImages (
                              playBtnIcon.get(),        // normal
                              playBtnIconHover.get(),   // hover
                              playBtnIconDown.get(),    // down
                              nullptr,               // disabled
                              nullptr
                          
        );
        
        pauseButton.setImages (
                               pauseBtnIcon.get(),        // normal
                               pauseBtnIconHover.get(),   // hover
                               pauseBtnIconDown.get(),    // down
                               nullptr,               // disabled
                               nullptr
                           
         );
        
        stopButton.setImages(
                             stopBtnIcon.get(),        // normal
                             stopBtnIconHover.get(),   // hover
                             stopBtnIconDown.get(),    // down
                             nullptr,               // disabled
                             nullptr
                         
       );
        
        
        
        
        //TODO move this to fileManager
        //adding wav and aiff as well as the ones in projucer setup
        formatManager.registerBasicFormats();
        
        //passing our MainComponent object as a listener to respond
        //the class constructor must inherit from change listener for this to work
        transportSource.addChangeListener (this);
        
        /**
         The AudioThumbnail class is also a type of ChangeBroadcaster class.
         We can register as a listener for changes [6](in our MainContentComponent constructor).
         These changes will be when the AudioThumbnail object has changed such that we need to update our drawing of the waveform.
         */
        thumbnail.addChangeListener(this);
        
        //0 audio inputs, 2 audio outputs
        setAudioChannels(0,2);
        
        //starting our playhead. updates every 40ms
        startTimerHz(165);
        
        
        
        
}

MainComponent::~MainComponent()
{
    //need to shutdown our references
    shutdownAudio();
}




//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.fillAll(juce::Colour::fromString("0xff595350"));
    
    //funky size as color thing
    //g.fillAll(juce::Colour(colorAsSize));
    int vpadding = 15;
    int hpadding = 30;
    
    //creating a rectangle named thumbnailBounds
    juce::Rectangle<int> thumbnailBounds (
        getX()+hpadding, //x position
        getY()+openFileButton.getBottom()+vpadding, //y position
        getWidth() - 2*hpadding, //width
        playButton.getBottom() - playButton.getHeight() - openFileButton.getBottom() - 2*vpadding ); //heigth

    if (thumbnail.getNumChannels() == 0)
        paintIfNoFileLoaded (g, thumbnailBounds);
    else
        paintIfFileLoaded (g,thumbnailBounds);
    //background color
    //g.fillAll(juce::Colour::fromString("0xff000000"));
    g.setFont (juce::FontOptions (15.0f));//bottom txt size
    g.setColour (juce::Colours::white);
    g.drawText (currentSizeAsString, getLocalBounds(), juce::Justification::bottomLeft, false);//need to add margin
    
}

void MainComponent::resized()
{
    
    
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
    colorAsSize = 0xff000000 | rgb;
    
    
    
    
    currentSizeAsString =
        "Size: " + juce::String (getWidth()) +
        " x " + juce::String (getHeight()) +
        "  RGB: 0x" +
        juce::String::toHexString (rgb).paddedLeft ('0', 6);
    //funky way to set position on screen. Need more modular way


    float playBtnSize = getHeight()/8;
    float otherBtnsSize = getHeight()/10;
    float buttonMargin = 15.0;
    float openFileBtnWidth = getWidth()/3;
    int openFileBtnHeight = getHeight()/10;
    
    playButton.setBounds(getWidth()/2-playBtnSize/2,       //x
                         (getHeight()/5)*4 - playBtnSize/2,  //y
                          playBtnSize,        //width
                          playBtnSize);       //height
 
    pauseButton.setBounds(playButton.getBounds().
                         withSizeKeepingCentre(otherBtnsSize, otherBtnsSize).
                         //need to account for pauseBtn width when calculating next x position with respect to right edge
                         withX(playButton.getX() - (otherBtnsSize + buttonMargin) ));

    stopButton.setBounds(playButton.getBounds().
                         withSizeKeepingCentre(otherBtnsSize, otherBtnsSize).
                         withX(playButton.getX() + (playBtnSize + buttonMargin))); //notice "+"

    openFileButton.setBounds(getWidth()/2-openFileBtnWidth/2, //x
                             (float(getHeight())/5)*1-openFileBtnHeight, //y
                             openFileBtnWidth, //width
                             48); //height
    

    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    // update their positions.
}
