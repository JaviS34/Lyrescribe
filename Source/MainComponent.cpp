#include "MainComponent.h"


//==============================================================================
MainComponent::MainComponent(): mainFileState(Stopped),
                                //this must be first since it's an argument to the following
                                thumbnailCache (5),
                                //this value governs the resolution of the low quality view
                                thumbnail (1024, formatManager, thumbnailCache)
    {
        //initial main component size
        setSize(720,480);
    
        //waveform setup
        
    
        juce::Image playBtnIcon = juce::ImageCache::getFromMemory(BinaryData::playButtonWhite_png,BinaryData::playButtonWhite_pngSize);
        juce::Image pauseBtnIcon = juce::ImageCache::getFromMemory(BinaryData::pauseButton_png,BinaryData::pauseButton_pngSize);
        juce::Image stopBtnIcon = juce::ImageCache::getFromMemory(BinaryData::stopButton_png,BinaryData::stopButton_pngSize);
        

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
        openFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour::fromString("0x#ff002067"));
        openFileButton.setOpaque(false);
        openFileButton.setEnabled(true);
        
        float buttonOpacityOver = 0.8f;
        float buttonOpacityDown = 0.5f;
        
        
        playButton.setImages (
            false, // resizeButtonNowToFitThisImage
            true, // rescaleImagesWhenButtonSizeChanges
            true,  // preserveImageProportions
            playBtnIcon, 1.0f, juce::Colours::transparentBlack, // normal state
            playBtnIcon, buttonOpacityOver, juce::Colours::transparentBlack,   // over state
            playBtnIcon, buttonOpacityDown, juce::Colours::transparentBlack    // down state
        );
        
        pauseButton.setImages (
            false, // resizeButtonNowToFitThisImage
            true, // rescaleImagesWhenButtonSizeChanges
            true,  // preserveImageProportions
            pauseBtnIcon, 1.0f, juce::Colours::transparentBlack, // normal state
            pauseBtnIcon, buttonOpacityOver, juce::Colours::transparentBlack,   // over state
            pauseBtnIcon, buttonOpacityDown, juce::Colours::transparentBlack    // down state
        );
        
        stopButton.setImages(
            false, // resizeButtonNowToFitThisImage
               true, // rescaleImagesWhenButtonSizeChanges
               true,  // preserveImageProportions
               stopBtnIcon, 1.0f, juce::Colours::transparentBlack, // normal state
               stopBtnIcon, buttonOpacityOver, juce::Colours::transparentBlack,   // over state
               stopBtnIcon, buttonOpacityDown, juce::Colours::transparentBlack    // down state
        );
        
        
        
        
        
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
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    //g.fillAll(juce::Colour(0xff485685));
    
    //funky size as color thing
    //g.fillAll(juce::Colour(colorAsSize));
    int padding = 30;
    
    //creating a rectangle named thumbnailBounds
    juce::Rectangle<int> thumbnailBounds (
        getX()+padding, //x position
        getY()+openFileButton.getBottom()+padding, //y position
        getWidth() - 2*padding, //width
        playButton.getBottom() - playButton.getHeight() - openFileButton.getBottom() - 2*padding ); //heigth

    if (thumbnail.getNumChannels() == 0)
        paintIfNoFileLoaded (g, thumbnailBounds);
    else
        paintIfFileLoaded (g,thumbnailBounds);
    //background color
    //g.fillAll(juce::Colour::fromString("0xff000000"));
    g.setFont (juce::FontOptions (25.0f));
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
        
        int openFileBtnWidth = 256;
        
        
        currentSizeAsString =
            "Size: " + juce::String (getWidth()) +
            " x " + juce::String (getHeight()) +
            "  RGB: 0x" +
            juce::String::toHexString (rgb).paddedLeft ('0', 6);
        //funky way to set position on screen. Need more modular way
        playButton.setBounds(getWidth()/2-24, (getHeight()/5)*4-48, 48, 48);
        pauseButton.setBounds(getWidth()/2-84, (getHeight()/5)*4-48, 48, 48);
        stopButton.setBounds(getWidth()/2+36, (getHeight()/5)*4-48, 48, 48);
        openFileButton.setBounds(getWidth()/2-openFileBtnWidth/2, (getHeight()/5)*1-48, openFileBtnWidth, 48);
        

    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    // update their positions.
}
