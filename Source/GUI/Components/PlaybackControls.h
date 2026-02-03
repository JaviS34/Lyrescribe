#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "State/AudioState.h"
#include "Audio/AudioEngine.h"
#include "LyrescribeBinaryData.h"
#include "Haptics/Haptics.h"
#include "GLOBAL_CONSTANTS.h"

//does this need a timer?
class PlaybackControls: public juce::Component, private juce::ChangeListener, private juce::Slider::Listener {
    
public:


    PlaybackControls(AudioState& state, AudioEngine& engine): audioState(state), audioEngine(engine){

        //listening to audio state so we can update
        audioState.addChangeListener(this);

        //adding out buttons to the Component
        playBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButton_svg, Lyrescribe::BinaryData::playButton_svgSize);
        playBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButtonLight_svg, Lyrescribe::BinaryData::playButtonLight_svgSize);
        playBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::playButtonDark_svg, Lyrescribe::BinaryData::playButtonDark_svgSize);

        pauseBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButton_svg,Lyrescribe::BinaryData::pauseButton_svgSize);
        pauseBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButtonLight_svg,Lyrescribe::BinaryData::pauseButtonLight_svgSize);
        pauseBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::pauseButtonDark_svg,Lyrescribe::BinaryData::pauseButtonDark_svgSize);


        stopBtnIcon      = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButton_svg,Lyrescribe::BinaryData::stopButton_svgSize);
        stopBtnIconHover = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButtonLight_svg,Lyrescribe::BinaryData::stopButtonLight_svgSize);
        stopBtnIconDown  = juce::Drawable::createFromImageData(Lyrescribe::BinaryData::stopButtonDark_svg,Lyrescribe::BinaryData::stopButtonDark_svgSize);

        //setting our buttons images=================================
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

        addAndMakeVisible(&playButton);
        /*Binding our button to the function upon click
        accessible now that we've added the reference in add and make visible
        Creating lambda function object. Will assign to data member onClick, meaning it can change dynamically
        onClick belongs to the button and will be overwritten with the lambda.
        Only one callback can exist at a time.
        [this] is a lambda capture list, it defines what the function can access.
        We make playBtnClicked function to be what happens when
        whoever "this" points to executes onClick.
        "this" being our button in this case
         */
        playButton.onClick = [this] {playBtnClicked();};
        //playButton.onStateChange = {[this] {Haptics::tick();}};
        playButton.setEnabled(false);

        //same process for stop button
        addAndMakeVisible(&stopButton);
        stopButton.onClick = [this] {stopBtnClicked();};
        stopButton.setEnabled(false);

        addAndMakeVisible(&pauseButton);
        pauseButton.onClick = [this] {pauseBtnClicked();};
        pauseButton.setEnabled(false);

        //sliders
        addAndMakeVisible(&volumeSlider);
        volumeSlider.addListener(this);
        volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        volumeSlider.setRange(0,100,1.0);
        volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,60,32);

        volumeSlider.setValue(100);
        volumeSlider.setNumDecimalPlacesToDisplay(2);
        volumeSlider.isTextBoxEditable();

        addAndMakeVisible(&volumeLabel);
        volumeLabel.setText("Volume",juce::dontSendNotification);
        //volumeLabel.attachToComponent(&volumeSlider,false);
        //volumeLabel.setBounds(volumeLabel.getBounds().withTrimmedBottom(10));

        
    }
    ~PlaybackControls() override
    {
        // Important: remove listener in destructor!
        audioState.removeChangeListener(this);
        volumeSlider.removeListener(this);
    }
    //updating based on the state that we will receive from AudioEngine
    void updateFromState(PlaybackState currentPlaybackState);


    //=================Button Functions=====================================
    void playPauseBtnClicked();

    void playBtnClicked();

    void stopBtnClicked();

    void pauseBtnClicked();

    void sliderValueChanged (juce::Slider* slider) override;


    
    
private:
    //initializing our Buttons
    //juce::DrawableButton playPauseButton;
    juce::DrawableButton stopButton  { "Stop Button",  juce::DrawableButton::ImageFitted };
    std::unique_ptr<juce::Drawable> stopBtnIcon;
    std::unique_ptr<juce::Drawable> stopBtnIconHover;
    std::unique_ptr<juce::Drawable> stopBtnIconDown;
    
    juce::DrawableButton playButton  { "Play Button",  juce::DrawableButton::ImageFitted };
    std::unique_ptr<juce::Drawable> playBtnIcon;
    std::unique_ptr<juce::Drawable> playBtnIconHover;
    std::unique_ptr<juce::Drawable> playBtnIconDown;
    
    juce::DrawableButton pauseButton { "Pause Button", juce::DrawableButton::ImageFitted };
    std::unique_ptr<juce::Drawable> pauseBtnIcon;
    std::unique_ptr<juce::Drawable> pauseBtnIconHover;
    std::unique_ptr<juce::Drawable> pauseBtnIconDown;

    juce::Rectangle<int> playbackButtons;

    juce::Slider volumeSlider;
    juce::Label volumeLabel;
    //double volumeCurrentValue = 0.0f;
    double volumeLastValue = 0.0f;

    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    
    //must override these
    void paint (juce::Graphics&) override;
    void resized() override;

    //our audioState
    AudioState& audioState;
    AudioEngine& audioEngine;

    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackControls)
};

