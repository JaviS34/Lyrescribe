#include "PlaybackControls.h"

void PlaybackControls::updateFromState(PlaybackState currentPlaybackState){
    //Only evaluate if we've loaded a file
    if(appState.getFileLoadedFlag()) {

        if (currentPlaybackState == PlaybackState::Playing){
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(true);
            return;
        }
        if (currentPlaybackState == PlaybackState::Paused){
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
            return;
        }
        if (currentPlaybackState == PlaybackState::Stopped || currentPlaybackState == PlaybackState::Stopping){
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
            return;
        }
    }
    else{
        playButton.setEnabled(false);
        stopButton.setEnabled(false);
        pauseButton.setEnabled(false);
        return;
    }
}

//=================Button Functions=====================================



void PlaybackControls::sliderValueChanged (juce::Slider* slider){
    if (slider == &volumeSlider){
        if(int(volumeSlider.getValue()) % 25 == 0 && int(volumeLastValue) != int(volumeSlider.getValue())){
            Haptics::tick();
        }
        //audioEngine.requestVolume(volumeSlider.getValue());
        volumeLastValue = volumeSlider.getValue();
    }

}

void PlaybackControls::paint(juce::Graphics& g){
    float const cornerRoundness =  LyreGlobals::CORNER_ROUNDNESS;
    g.setColour(LyreGlobals::PLAYBACK_CTRLS_BKG_COLOR);
    juce::Path clipPath;
    clipPath.addRoundedRectangle(getLocalBounds(), cornerRoundness);
    g.saveState();
    g.reduceClipRegion(clipPath);
    g.fillAll();
    g.restoreState();

}
void PlaybackControls::resized(){
    int playBtnSize  = 100;
    int sideBtnSize  = playBtnSize - 10;
    int spacing      = 12;

    //pauseButton.setSize(playBtnSize,playBtnSize);
    auto bounds = getLocalBounds().reduced(0);
    auto volumeBounds = bounds.removeFromLeft(bounds.getWidth()/3);

    volumeSlider.setBounds(volumeBounds.withY(volumeBounds.getY()*4));
    volumeLabel.attachToComponent(&volumeSlider,false);

    pauseButton.setBounds(bounds.removeFromRight(50));
    playButton.setBounds(bounds.removeFromRight(50));
    stopButton.setBounds(bounds.removeFromRight(50));
    playbackLocationIndicator.setBounds(bounds.removeFromRight(100));
}

//TODO move to app controller
bool PlaybackControls::keyPressed(const juce::KeyPress &k) {
    /*
    //ignore if no file has been loaded
    if(appState.getFileLoadedFlag() == 0)
        return false;

    if (k.getKeyCode() == togglePlaybackKey) {
        if(appState.getPlaybackState() == PlaybackState::Playing){
            audioEngine.requestPause();
            return true;
        }
        if(appState.getPlaybackState() == PlaybackState::Stopped || appState.getPlaybackState() == PlaybackState::Paused){
            audioEngine.requestStart();
            return true;
        }
    }
    if (k.getKeyCode() == customRewindKey || k.getKeyCode() == customFastForwardKey){
        if(appState.getPlayheadMode()!=PlayheadMode::Scrubbing){
            appState.setPlayheadMode(PlayheadMode::Scrubbing);

            appState.setScrubDirection(k.getKeyCode() == customFastForwardKey? 1 : -1);

            if(appState.getPlaybackState() == PlaybackState::Playing){
                appState.setWantsPlayback(true);
                audioEngine.requestPause();
            }
            else{
                appState.setWantsPlayback(false);
            }
        }
        return true;
    }
    return false;
    */
    return true;
}
//TODO move to app controller
bool PlaybackControls::keyStateChanged(bool isKeyDown) {

    if(appState.getPlayheadMode()==PlayheadMode::Scrubbing){
        if(! juce::KeyPress::isKeyCurrentlyDown(customRewindKey) &&
        ! juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey)){

            appState.setPlayheadMode(PlayheadMode::FollowingTransport);
            //TODO move this to the app state interaction.
            /*
            if(appState.getWantsPlayback()) {
                audioEngine.requestStart();
            }
             */
        }
        //consumed the event even though we didn't do anything yet.
        return true;
    }
    //did not consume the event
    return false;
}

//Listener Callbacks=======================================================================
//TODO - use value tree to update: better way.
void PlaybackControls::changeListenerCallback(juce::ChangeBroadcaster* source){
    if (source == &appState){
        updateFromState(appState.getPlaybackState());
    }
}

//Timer Callbacks=======================================================================
void PlaybackControls::timerCallback(){
        //JUCES code to format our display( ONLY DISPLAY)
        if (appState.getPlaybackState() == PlaybackState::Playing){
            //TODO remove engine direct call
           /* juce::RelativeTime position (appState.getCurrentPosition());
            auto minutes = ((int) position.inMinutes()) % 60;
            auto seconds = ((int) position.inSeconds()) % 60;
            auto millis  = ((int) position.inMilliseconds()) % 1000;

            auto positionString = juce::String::formatted ("%02d:%02d:%03d", minutes, seconds, millis);

            playbackLocationIndicator.setText (positionString, juce::dontSendNotification);
            */
        }
        else
        {
            playbackLocationIndicator.setText ("Stopped", juce::dontSendNotification);
        }
    repaint();
}