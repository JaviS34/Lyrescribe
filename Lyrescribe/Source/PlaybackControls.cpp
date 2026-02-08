#include "PlaybackControls.h"

void PlaybackControls::updateFromState(PlaybackState currentPlaybackState)
{
    //Only evaluate if we've loaded a file
    if(audioState.getFileLoadedFlag()) {

        if (currentPlaybackState == PlaybackState::Playing)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(true);
            return;
        }
        if (currentPlaybackState == PlaybackState::Paused)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
            return;
        }
        if (currentPlaybackState == PlaybackState::Stopped || currentPlaybackState == PlaybackState::Stopping)
        {
            playButton.setEnabled(true);
            stopButton.setEnabled(true);
            pauseButton.setEnabled(false);
            return;
        }
    }
    else
    {
        playButton.setEnabled(false);
        stopButton.setEnabled(false);
        pauseButton.setEnabled(false);
        return;
    }
}

//=================Button Functions=====================================
void PlaybackControls::playPauseBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused){
        //if we're stopped or paused, restart playback
        audioState.changePlaybackState(PlaybackState::Starting);
        return;
    }
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        //if we're playing, change state to pausing
        //this flag will trigger a change update.
        //audioState.setRestartPlaybackFlag(true);
        audioEngine.requestRestart();//================+TODO possible issue in this logic
}
void PlaybackControls::playBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused){
        //if we're stopped or paused, restart playback
        audioEngine.requestStart();
        return;
    }
    if (audioState.getPlaybackState() == PlaybackState::Playing){
        //if we're playing, request restart
        audioEngine.requestRestart();
        return;
    }
}
void PlaybackControls::stopBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Playing){
        audioEngine.requestPause();
        return;
    }
    if(audioState.getPlaybackState() == PlaybackState::Paused){
        audioEngine.requestStop();
        return;
    }

}
void PlaybackControls::pauseBtnClicked(){
    if (audioState.getPlaybackState() == PlaybackState::Playing)
        audioEngine.requestPause();
}

void PlaybackControls::sliderValueChanged (juce::Slider* slider){
    if (slider == &volumeSlider){
        if(int(volumeSlider.getValue()) % 25 == 0 && int(volumeLastValue) != int(volumeSlider.getValue())){
            Haptics::tick();
        }
        audioEngine.requestVolume(volumeSlider.getValue());
        volumeLastValue = volumeSlider.getValue();
    }

}



void PlaybackControls::paint(juce::Graphics& g)
{
    float const cornerRoundness =  LyreGlobals::CORNER_ROUNDNESS;
    g.setColour(LyreGlobals::PLAYBACK_CTRLS_BKG_COLOR);
    juce::Path clipPath;
    clipPath.addRoundedRectangle(getLocalBounds(), cornerRoundness);
    g.saveState();
    g.reduceClipRegion(clipPath);
    g.fillAll();
    g.restoreState();

}

void PlaybackControls::resized()
{
    int playBtnSize  = 100;
    int sideBtnSize  = playBtnSize - 10;
    int spacing      = 12;
/*
    // 1️⃣ Center play button
    playButton.centreWithSize(playBtnSize, playBtnSize);

    auto playBounds = playButton.getBounds();

    // 2️⃣ Left button
    pauseButton.setBounds(
            playBounds.getX() - spacing - sideBtnSize,
            playBounds.getCentreY() - sideBtnSize / 2,
            sideBtnSize,
            sideBtnSize
    );

    // 3️⃣ Right button
    stopButton.setBounds(
            playBounds.getRight() + spacing,
            playBounds.getCentreY() - sideBtnSize / 2,
            sideBtnSize,
            sideBtnSize
    );
    */
    //pauseButton.setSize(playBtnSize,playBtnSize);
    auto bounds = getLocalBounds().reduced(0);
    auto volumeBounds = bounds.removeFromLeft(bounds.getWidth()/3);
    DBG(bounds.getY());
    volumeSlider.setBounds(volumeBounds.withY(volumeBounds.getY()*4));
    volumeLabel.attachToComponent(&volumeSlider,false);
    pauseButton.setBounds(bounds.removeFromRight(50));

    playButton.setBounds(bounds.removeFromRight(50));
    stopButton.setBounds(bounds.removeFromRight(50));
    //playbackLocationIndicator.centreWithSize(40,20);

    /*
    playButton.centreWithSize(playBtnSize,playBtnSize);       //height

    pauseButton.setBounds(playButton.getBounds().
            withSizeKeepingCentre(sideBtnSize, sideBtnSize).
            //need to account for pauseBtn width when calculating next x position with respect to right edge
            withX(playButton.getX() - (sideBtnSize + spacing) ));

    stopButton.setBounds(playButton.getBounds().
            withSizeKeepingCentre(sideBtnSize, sideBtnSize).
            withX(playButton.getX() + (playBtnSize + spacing))); //notice "+"

    volumeSlider.setBounds(pauseButton.getBounds().withX(0).withWidth(pauseButton.getX()).reduced(5,0));
    volumeLabel.setBounds(0,0);
*/
}

bool PlaybackControls::keyPressed(const juce::KeyPress &k) {
    //ignore if no file has been loaded
    if(audioState.getFileLoadedFlag() == 0)
        return false;

    if (k.getKeyCode() == togglePlaybackKey) {
        if(audioState.getPlaybackState() == PlaybackState::Playing){
            audioEngine.requestPause();
            return true;
        }
        if(audioState.getPlaybackState() == PlaybackState::Stopped || audioState.getPlaybackState() == PlaybackState::Paused){
            audioEngine.requestStart();
            return true;
        }
    }
    if (k.getKeyCode() == customRewindKey || k.getKeyCode() == customFastForwardKey){
        if(!isScrubbing){
            isScrubbing = true;
            scrubDirection = (k.getKeyCode() == customFastForwardKey? 1 : -1);

            if(audioState.getPlaybackState() == PlaybackState::Playing){
                wasPlayingBeforeScrub = true;
                audioEngine.requestPause();
            }
            else{
                wasPlayingBeforeScrub = false;
            }
        }
        return true;
    }
    return false;
}

bool PlaybackControls::keyStateChanged(bool isKeyDown) {

    if(isScrubbing){
        if(! juce::KeyPress::isKeyCurrentlyDown(customRewindKey) &&
        ! juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey)){
            isScrubbing = false;
            if(wasPlayingBeforeScrub) {
                audioEngine.requestStart();
            }
        }
        //consumed the event even though we didn't do anything yet.
        return true;
    }
    //did not consume the event
    return false;
}

//Listener Callbacks=======================================================================
void PlaybackControls::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source == &audioState){
        updateFromState(audioState.getPlaybackState());
    }

}

//Timer Callbacks=======================================================================
void PlaybackControls::timerCallback(){
    if(isScrubbing){
       audioEngine.requestPositionShift(scrubDirection * scrubDuration);
    }
    repaint();
}