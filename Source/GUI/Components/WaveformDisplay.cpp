#include "GUI/Components/WaveformDisplay.h"

juce::Rectangle<int> playHeadArea;

void WaveformDisplay::paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    //auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS * 0.5f);
    auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);
    //background
    g.setColour(LyreGlobals::WFM_BCK_COLOR);
    //need to convert to float for the other bounds to work since they're ints.
    g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(bounds,LyreGlobals::WFM_CORNER_ROUNDNESS,LyreGlobals::BORDER_THICKNESS);
    g.setColour(juce::Colours::black);
    g.setFont (juce::FontOptions (15.0f));
    g.drawFittedText("No File Loaded", bounds.toNearestInt(), juce::Justification::centred, 1);
}
void WaveformDisplay::paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    //auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS * 0.5f);
    auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);
    g.setColour(LyreGlobals::WFM_BCK_COLOR);
    //background
    g.fillRoundedRectangle (bounds.reduced(LyreGlobals::BORDER_THICKNESS),LyreGlobals::WFM_CORNER_ROUNDNESS);
    //border
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(bounds,LyreGlobals::WFM_CORNER_ROUNDNESS,LyreGlobals::BORDER_THICKNESS);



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

    //creating clipping path for the playhead to work with the rounded corners
    juce::Path clipPath;
    clipPath.addRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
    g.saveState();
    g.reduceClipRegion(clipPath);

    //=========playhead================
    //length in seconds
    auto audioLength = (float) thumbnail.getTotalLength();
    auto audioPosition = (float) displayedTime;
    //percentage of file in seconds in scaled by our width, offset by out x coordinate
    auto drawPosition = (audioPosition / audioLength) * (float) thumbnailBounds.getWidth()
                        + (float) thumbnailBounds.getX();
    playHeadArea = {int(drawPosition), thumbnailBounds.getY(), LyreGlobals::PLAY_HEAD_THICKNESS, thumbnailBounds.getHeight()};
    //g.drawLine(drawPosition, (float) thumbnailBounds.getY(), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);

    g.setColour(juce::Colours::darkorange.darker(0.3f));
    g.fillRect(thumbnailBounds.getIntersection(playHeadArea).toFloat());

    //need to restore the original clip region
    g.restoreState();

}

double WaveformDisplay::xToTime(float mouseX) const
{

    auto bounds = getLocalBounds().toFloat();

    auto proportion =
            (mouseX - bounds.getX()) / bounds.getWidth();

    proportion = juce::jlimit (0.0f, 1.0f, proportion);

    return proportion * thumbnail.getTotalLength();
}




void WaveformDisplay::mouseDown (const juce::MouseEvent& e)
{
    startTime  = displayedTime;
    targetTime = xToTime ((float) e.position.x);
    seekProgress = 0.0;

    playheadMode = PlayheadMode::AnimatingSeek;

    wasPlaying = audioState.getPlaybackState() == PlaybackState::Playing;
    if (wasPlaying)
        audioEngine.requestPause();

    audioEngine.requestPlaybackPosition (targetTime);
}
void WaveformDisplay::mouseDrag (const juce::MouseEvent& e)
{
    playheadMode = PlayheadMode::Scrubbing;

    displayedTime = xToTime ((float) e.position.x);
    audioEngine.requestPlaybackPosition (displayedTime);
}
void WaveformDisplay::mouseUp   (const juce::MouseEvent& e)
{


    if (wasPlaying){
        audioEngine.requestStart();
        playheadMode = PlayheadMode::FollowingTransport;
    }


    wasPlaying = false;
}
void WaveformDisplay::timerCallback()
{
    constexpr double seekDuration = 0.2;
    constexpr double frameTime = 1.0 / 165.0;

    if (playheadMode == PlayheadMode::AnimatingSeek)
    {
        seekProgress += frameTime / seekDuration;
        seekProgress = juce::jmin (seekProgress, 1.0);

        displayedTime = juce::jmap (
                seekProgress,
                startTime,
                targetTime
        );


        if (seekProgress >= 1.0)
            playheadMode = PlayheadMode::FollowingTransport;
    }
    else if (playheadMode == PlayheadMode::FollowingTransport)
    {
        displayedTime = audioEngine.getCurrentPosition();
    }

    repaint();
}
