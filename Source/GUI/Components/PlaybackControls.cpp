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
        audioEngine.requestRestart();//================+TODO possible issue in this logic
}

void PlaybackControls::playBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused)
    {
        //if we're stopped or paused, restart playback
        audioEngine.requestStart();
    }
    else if (audioState.getPlaybackState() == PlaybackState::Playing)
        //if we're playing, request restart
        audioEngine.requestStart();
}

void PlaybackControls::stopBtnClicked()
{
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        audioEngine.requestPause();
    else if (audioState.getPlaybackState() == PlaybackState::Paused)
        //don't like this implementation!! I want all logic to live inside the state machine!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        audioState.changePlaybackState(PlaybackState::Stopped);
}

void PlaybackControls::pauseBtnClicked()
{
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        audioEngine.requestPause();

}