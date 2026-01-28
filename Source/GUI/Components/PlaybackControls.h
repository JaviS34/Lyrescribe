#pragma once
#include "MainComponent.h"
#include "State/AudioState.h"
#include "Audio/AudioEngine.h"


class PlaybackControls: private juce::Timer, public juce::Component, private juce::ChangeListener {
    
public:
    PlaybackControls(AudioState& state, AudioEngine& engine): audioState(state), audioEngine(engine){
        audioState.addChangeListener(this);
    }
    ~PlaybackControls() override
    {
        // Important: remove listener in destructor!
        audioState.removeChangeListener(this);
    }
    //updating based on the state that we will receive from AudioEngine
    void updateFromState(PlaybackState currentPlaybackState);

    //=================Button Functions=====================================
    void playPauseBtnClicked();

    void playBtnClicked();

    void stopBtnClicked();

    void pauseBtnClicked();
    
    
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
    
    //must override these
    void paint (juce::Graphics&) override;
    void resized() override;

    //our audioState
    AudioState& audioState;
    AudioEngine& audioEngine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackControls)
};

