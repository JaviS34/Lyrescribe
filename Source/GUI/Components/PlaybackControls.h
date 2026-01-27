#pragma once
#include "MainComponent.h"


class PlaybackControls: private juce::Timer {
    
public:
    void enableButton();
    void disableButton();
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
    
    juce::TextButton     openFileButton;
    
    juce::Rectangle<int> playbackButtons;
    
    void timerCallback() override;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackControls)
}

