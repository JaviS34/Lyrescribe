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




//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/

//must make our class definition inherit from the components we have
class MainComponent  : public juce::ChangeListener
    
{
public:
    //==============================================================================
    
    MainComponent();
    ~MainComponent() override;


     
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    
    void paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
    {
        g.setColour(juce::Colour::fromString("0xff4C96DB"));

        //need to convert to float for the other bounds to work since they're ints.
        g.fillRoundedRectangle(thumbnailBounds.toFloat(), 25.0f);
        g.setColour(juce::Colours::white);
        g.setFont (juce::FontOptions (15.0f));
        g.drawFittedText("No File Loaded", thumbnailBounds, juce::Justification::centred, 1);
    }
    void paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
    {

        auto bounds = thumbnailBounds.toFloat();
        float cornerRoundness = 25.0f;
        g.setColour(juce::Colour::fromString("0xff4C96DB"));
        g.fillRoundedRectangle (bounds,cornerRoundness);

        //creating clipping path for the playhead to work with the rounded corners
        juce::Path clipPath;
        clipPath.addRoundedRectangle(bounds, cornerRoundness);

        g.saveState();
        g.reduceClipRegion(clipPath);
        
        g.setColour (juce::Colours::white);
        
        thumbnail.drawChannels (g,
            thumbnailBounds,
            0.0, // start time
            thumbnail.getTotalLength(), // end time
            0.95f); // vertical zoom, leaving some padding
        
        


        //=========playhead================
        //length in seconds
        auto audioLength = (float) thumbnail.getTotalLength();
        auto audioPosition = (float) audioEngine.getCurrentPosition();
        //percentage of file in seconds in scaled by our width, offset by out x coordinate
        auto drawPosition = (audioPosition / audioLength) * (float) thumbnailBounds.getWidth()
        + (float) thumbnailBounds.getX();
        
        //g.drawLine(drawPosition, (float) thumbnailBounds.getY(), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);
        juce::Rectangle<int> playHeadAread (drawPosition,thumbnailBounds.getY(),2.0f,thumbnailBounds.getHeight());
        g.setColour(juce::Colours::darkorange);
        g.fillRoundedRectangle(thumbnailBounds.getIntersection(playHeadAread).toFloat(), cornerRoundness);
        
        //need to restore the original clip region
        g.restoreState();
        
    }
    

    

    void thumbnailChanged()
    {//todo move this to 
        repaint();
    }
    
private:
    //==============================================================================
    // Your private member variables go here...
    
    //juce::String currentSizeAsString = "Lyrescribe ";
    
    

    
    bool restartRequested = false;
    
    void restartPlayback()
    {
        restartRequested = true;
        
        if(mainFileState == Playing)
            changePlaybackState(Stopping);
        else
        {
            //clearing flag since we may not service it afterwards.
            restartRequested = false;
            //need to start if we're not playing since this function handles both state transitions
            changePlaybackState(Starting);
        }
            
    }
    
    void pausePlayback()
    {
        changePlaybackState(Pausing);
    }
    
    void stopPlayback()
    {
        changePlaybackState(Stopping);
    }

    void startPlayback()
    {
        changePlaybackState(Starting);
    }

 
    
    
    //=================Button Functions=====================================
    void playPauseBtnClicked(){
        
        if (audioState.getPlaybackState() == audioState.PlaybackState::Stopped || audioState.getPlaybackState() == udioState.PlaybackState::Paused)
        {
            //if we're stopped or paused, restart playback
            
            changePlaybackState(Starting);
        }
        else if (mainFileState == Playing)
            //if we're playing, change state to pausing
            restartPlayback();
    }
    
    void playBtnClicked(){
        std::cout << mainFileState;
        if (mainFileState == Stopped || mainFileState == Paused)
        {
            //if we're stopped or paused, restart playback
            startPlayback();
        }
        else if (mainFileState == Playing)
            //if we're playing, request restart
        
            restartPlayback();
    }
    
    void stopBtnClicked()
    {
        if (mainFileState == Playing)
            pausePlayback();
        else if (mainFileState == Paused)
            //don't like this implementation!! I want all logic to live inside the state machine!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
            changePlaybackState(Stopped);
    }
    
    void pauseBtnClicked()
    {
        if (mainFileState == Playing)
            pausePlayback();
        
    }
    
    void openButtonClicked()
        {
            chooser = std::make_unique<juce::FileChooser> ("Select a Wave file to play...",
                                                           juce::File{},
                                                           "*.wav,*.mp3");                     // [7]
            auto chooserFlags = juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles;

            chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)     // [8]
            {
                auto file = fc.getResult();

                if (file != juce::File{})                                                // [9]
                {
                    auto* reader = formatManager.createReaderFor (file);                 // [10]

                    if (reader != nullptr)
                    {
                        auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);   // [11]
                        
                        audioEngine.setSource (newSource.get(), 0, nullptr, reader->sampleRate);       // [12]
                        playButton.setEnabled (true);                                                      // [13]
                        readerSource.reset (newSource.release());                                          // [14]
                        //also need to pass to the thumbnail
                        thumbnail.setSource(new juce::FileInputSource(file));
                    }
                }
            });
        }



    //Initializations
    AudioState audioState;
    AudioEngine audioEngine;
    PlaybackControls playbackControls;
    
    //initializing format manager. Allows reading different audio file types
    juce::AudioFormatManager formatManager;
    //Creating the reader that will read from format manager
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    
    
    
    //file chooser
    std::unique_ptr<juce::FileChooser> chooser;
    
    //audio visuals
    /**
     If statically allocated objects like this are used, it is important that the AudioThumbnailCache object
     is listed before the AudioThumbnail object since it is passed as an argument to the AudioThumbnail constructor.
     It is also important that the AudioFormatManager object [3] is listed before the AudioThumbnail object for the same reason.
     */
    juce::AudioThumbnailCache thumbnailCache;
    juce::AudioThumbnail thumbnail;
    

    //=================Playback Functions==========================
    
    juce::String currentSizeAsString;
    int colorAsSize = 0xff000000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)

};
