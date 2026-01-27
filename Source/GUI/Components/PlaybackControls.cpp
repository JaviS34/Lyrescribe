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
            playButton.setEnabled(true);s
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
        }
}

