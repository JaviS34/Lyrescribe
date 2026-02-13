#include "WaveformDisplay.h"

/*
inline void WaveformDisplay::drawContainer(juce::Graphics& g, juce::Rectangle<float> bounds, bool isRounded) {
    //bounds.toFloat();
    g.saveState();
    g.setColour(LyreGlobals::WFM_BCK_COLOR);
    if (isRounded) {
        g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
        g.setColour(juce::Colours::black);
        g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);
    }
    else {
        g.fillRect(bounds);
        g.setColour(juce::Colours::black);
        g.drawRect(bounds, LyreGlobals::BORDER_THICKNESS);
    }
    g.restoreState();
    return;
}
*/

void WaveformDisplay::paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    //need to convert to float for the other bounds to work since they're ints.
    auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);

    //calling function to draw since we need to reuse
   // drawContainer(g, bounds, drawRoundedCorners);
    g.setColour(LyreGlobals::WFM_BCK_COLOR);
    g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);

    //Font
    g.setColour(juce::Colours::black);
    g.setFont (juce::FontOptions (25.0f));
    g.drawFittedText("No File Loaded", bounds.toNearestInt(), juce::Justification::centred, 1);
}
void WaveformDisplay::paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);
    //Background
    //drawContainer(g, bounds, drawRoundedCorners);
    g.setColour(LyreGlobals::WFM_BCK_COLOR);
    g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);

    int numWfms = thumbnail.getNumChannels();
    int areaPerWfm = (bounds.toNearestInt().getHeight())/(numWfms);
    //color to draw the actual waveforms
    g.setColour (LyreGlobals::WFM_COLOR);
    for (int i=0;i<numWfms;i++){
        thumbnail.drawChannel (g,
                                bounds.toNearestInt().
                                    withHeight(areaPerWfm).
                                    withY(areaPerWfm*(i)),
                                0.0, // start time
                                thumbnail.getTotalLength(), // end time
                                0,  //channel num
                                0.95f); // vertical zoom, leaving some padding

    }
    //=======================================Playhead===========================================
    // 
    //creating clipping path for the playhead to work with the rounded corners
    juce::Path clipPath;
    clipPath.addRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
    g.saveState();
    g.reduceClipRegion(clipPath);

    //length in seconds
    auto audioLength = thumbnail.getTotalLength();
    auto audioPosition = displayedTime;
    //percentage of file in seconds in scaled by our width, offset by out x coordinate
    auto drawPosition = (audioPosition / audioLength) * thumbnailBounds.getWidth()
                        + thumbnailBounds.getX();
    playHeadArea = { 
        int(drawPosition), 
        thumbnailBounds.getY(), 
        LyreGlobals::PLAY_HEAD_THICKNESS, 
        thumbnailBounds.getHeight()};
    //g.drawLine(drawPosition, float(thumbnailBounds.getY()), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);

    g.setColour(juce::Colours::darkorange.darker(0.3f));
    g.fillRect(thumbnailBounds.getIntersection(playHeadArea).toFloat());

    //need to restore the original clip region
    g.restoreState();

}

double WaveformDisplay::xToTime(float mouseX) const{
    auto bounds = getLocalBounds().toFloat();
    auto proportion =
            (mouseX - bounds.getX()) / bounds.getWidth();
    proportion = juce::jlimit (0.0f, 1.0f, proportion);
    return proportion * thumbnail.getTotalLength();
}

//TODO MESSED UP MOUSE LOGIC ------------- NEEDS FULL REWORK AND REIMPLEMENTATION
//TODO potentially handle mouse logic somewhere else.
//TODO pass the mouse event and position clicked to the controller and let it handle it.
void WaveformDisplay::mouseDown (const juce::MouseEvent& e){
    if (e.mods.isLeftButtonDown()) {
        targetTime = xToTime((float)e.position.x);
        //seekProgress = 0.0;
        //haptic feedback variable
        lastDragPos = targetTime;
        audioEngine.requestPlaybackPosition(targetTime);
        //TODO uncomment this and fix the modes!
        //appState.setPlayheadMode(PlayheadMode::Scrubbing);
        //TODO this moves to app state
        /*
        wasPlaying = (appState.getPlaybackState() == PlaybackState::Playing);
        if (wasPlaying) {
            audioEngine.requestPause();
        }
        audioEngine.requestPlaybackPosition(targetTime);
         */
    }
    
}
void WaveformDisplay::mouseDrag (const juce::MouseEvent& e){
    //only work if left-click dragging
    if (e.mods.isLeftButtonDown()) {
        auto currentTime = xToTime((float)e.position.x);

        if (lastDragPos >= 0.0)
            checkForPeakCrossing(lastDragPos, currentTime);

        lastDragPos = currentTime;
        //TODO uncomment and fix!
        //appState.setPlayheadMode(PlayheadMode::Scrubbing);
        displayedTime = xToTime((float)e.position.x);
        audioEngine.requestPlaybackPosition(targetTime);
    }

}
void WaveformDisplay::mouseUp   (const juce::MouseEvent& e){
    //this should work according to JUCE's documentation since it keeps the last value
    if (e.mods.isLeftButtonDown()) {
        //need to let the animation finish and then catch up to the actual locations
        if(seekProgress>=1.0){
            //playheadMode = PlayheadMode::FollowingTransport;
        }
        audioEngine.requestPlaybackPosition(targetTime);
        if (wasPlaying) {
            audioEngine.requestStart();
            wasPlaying = false;
        }
    }
}

void WaveformDisplay::requestPlayheadPosition(double timeInSeconds){

    if (displayedTime > appState.getLoadedFileLength())
        displayedTime = appState.getLoadedFileLength();
    if (displayedTime < 0)
        displayedTime = 0;
    displayedTime = timeInSeconds;
}
void WaveformDisplay::timerCallback(){
    const double frameTime = 1.0 / timerRateHz;

    //TODO possible better way to do this
    if(appState.getPlayheadMode() == PlayheadMode::AnimatingSeek ||
       appState.getPlayheadMode() == PlayheadMode::Scrubbing) {
        displayedTime = appState.getDispPlaybackPosSec();
    }
    if (appState.getPlayheadMode() == PlayheadMode::FollowingTransport){
        displayedTime = appState.getDispPlaybackPosSec();
    }
    repaint();
}

//TODO REVIEW HAPTIC LOGIC, EVERYTHING IS PRETTY MUCH VIBE CODED!!!!!!
//===================Haptics-Mac==========================================
void WaveformDisplay::checkForPeakCrossing(double lastTime, double currentTime) {
    if (currentTime <= lastTime)
        return;
    constexpr float peakThreshold = 0.7f; // tweak
    constexpr int channel = 0;

    float minAmp = 0.0f, maxAmp = 0.0f;

    thumbnail.getApproximateMinMax(
            lastTime,
            currentTime,
            channel,
            minAmp,
            maxAmp
    );

    if (maxAmp >= peakThreshold)
        tryTriggerHaptic();

}
void WaveformDisplay::tryTriggerHaptic(){
    auto now = juce::Time::getMillisecondCounter();

    constexpr juce::uint32 minIntervalMs = 100; // ~12 Hz max

    if (now - lastHapticTime < minIntervalMs)
        return;

    lastHapticTime = now;
    Haptics::tick();
}
//===================PlayHead Functions===================================
void WaveformDisplay::smoothScrub(double seconds){
    //isAnimatingSeek = true;
    //In case we repeat the action

    double currentTime = audioEngine.getCurrentPosition();

    startTime = currentTime;

    targetTime = currentTime + seconds;

    double fileLength = audioEngine.getFileLengthInSeconds();
    if (targetTime > fileLength)
        targetTime = fileLength;
    if (targetTime < 0)
        targetTime = 0;

    //setting our mode
    appState.setPlayheadMode(PlayheadMode::AnimatingSeek);


}

void WaveformDisplay::animatePlayhead(double timeToShift, double duration){
    //if animating, may be unnecessary
    if (appState.getPlayheadMode() == PlayheadMode::AnimatingSeek)
    {
        seekProgress += timerRateHz / duration;
        seekProgress = juce::jmin (seekProgress, 1.0);

        startTime=audioEngine.getCurrentPosition();
        targetTime = startTime + timeToShift;

        displayedTime = juce::jmap(
                seekProgress,
                startTime,
                targetTime);

        if (seekProgress >= 1.0){
           // appState.setPlayheadMode(PlayheadMode::FollowingTransport);
        }
    }
}
