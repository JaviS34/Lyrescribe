#include "PlaybackControls.h"

void PlaybackControls::updateFromState(PlaybackState currentPlaybackState)
{
        
        if (currentPlaybackState == PlaybackState::Playing)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(true);
        }
        else if (currentPlaybackState == PlaybackState::Paused)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
        }
        
        else if (currentPlaybackState == PlaybackState::Stopped)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
        }
}

//=================Button Functions=====================================
void PlaybackControls::playPauseBtnClicked(){

    if (audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused)
    {
        //if we're stopped or paused, restart playback
        audioState.changePlaybackState(PlaybackState::Starting);
    }
    else if (audioState.getPlaybackState() == PlaybackState::Playing)
        //if we're playing, change state to pausing
        audioState.setRestartPlaybackFlag(true);
        //audioEngine.requestRestart();//================+TODO possible issue in this logic
}

void PlaybackControls::playBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused)
    {
        //if we're stopped or paused, restart playback
        //audioEngine.requestStart();
        audioState.changePlaybackState(PlaybackState::Starting);
    }
    else if (audioState.getPlaybackState() == PlaybackState::Playing)
        //if we're playing, request restart
        audioState.changePlaybackState(PlaybackState::Starting);
}

void PlaybackControls::stopBtnClicked()
{
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        audioState.changePlaybackState(PlaybackState::Pausing);
    else if (audioState.getPlaybackState() == PlaybackState::Paused)
        audioState.changePlaybackState(PlaybackState::Stopped);
}

void PlaybackControls::pauseBtnClicked()
{
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        //audioEngine.requestPause();
        audioState.changePlaybackState(PlaybackState::Pausing);

}

//Get rid of this one



void PlaybackControls::changeListenerCallback(juce::ChangeBroadcaster*)
{
    updateFromState(audioState.getPlaybackState());
}


void PlaybackControls::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::grey);
}

void PlaybackControls::resized()
{
    auto bounds = getLocalBounds().reduced(10);
    bounds.removeFromLeft(10);
    playButton.setBounds(bounds.removeFromLeft(100));
    bounds.removeFromLeft(10);
    stopButton.setBounds(bounds.removeFromLeft(100));
}
