#include "GUI/Components/WaveformDisplay.h"

juce::Rectangle<int> playHeadArea;

void WaveformDisplay::paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    g.setColour(juce::Colour::fromString("0xff4C96DB"));
    //need to convert to float for the other bounds to work since they're ints.
    g.fillRoundedRectangle(thumbnailBounds.toFloat(), 25.0f);
    g.setColour(juce::Colours::white);
    g.setFont (juce::FontOptions (15.0f));
    g.drawFittedText("No File Loaded", thumbnailBounds, juce::Justification::centred, 1);
}
void WaveformDisplay::paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    auto bounds = thumbnailBounds.toFloat();
    float cornerRoundness = 25.0f;
    g.setColour(juce::Colour::fromString("0xff4C96DB"));
    g.fillRoundedRectangle (bounds,cornerRoundness);

    //creating clipping path for the playhead to work with the rounded corners
    juce::Path clipPath;
    clipPath.addRoundedRectangle(bounds, cornerRoundness);
    g.saveState();
    g.reduceClipRegion(clipPath);
    g.setColour (juce::Colours::white);
    thumbnail.drawChannels (g,
                            thumbnailBounds,
                            0.0, // start time
                            thumbnail.getTotalLength(), // end time
                            0.95f); // vertical zoom, leaving some padding

    //=========playhead================
    //length in seconds
    auto audioLength = (float) thumbnail.getTotalLength();
    auto audioPosition = (float) audioEngine.getCurrentPosition();
    //percentage of file in seconds in scaled by our width, offset by out x coordinate
    auto drawPosition = (audioPosition / audioLength) * (float) thumbnailBounds.getWidth()
                        + (float) thumbnailBounds.getX();
    playHeadArea = {int(drawPosition), thumbnailBounds.getY(), 2, thumbnailBounds.getHeight()};
    //g.drawLine(drawPosition, (float) thumbnailBounds.getY(), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);

    g.setColour(juce::Colours::darkorange);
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

    // Audio jumps immediately
    audioEngine.requestPlaybackPosition(targetTime);

    if(audioState.getPlaybackState() == PlaybackState::Playing)
    {
        audioEngine.requestPause();
        wasPlaying = true;
    }
    audioEngine.requestPlaybackPosition (targetTime);

    repaint();
}
void WaveformDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (! isScrubbing)
        return;

    audioEngine.requestPlaybackPosition(xToTime ((float) e.position.x));
    repaint();
}
void WaveformDisplay::mouseUp   (const juce::MouseEvent& e)
{
    isScrubbing = false;
    if(wasPlaying)
    {
        audioEngine.requestStart();
        wasPlaying=false;
    }


    lastPlayheadPos = xToTime(e.position.x);
}
void WaveformDisplay::timerCallback()
{
    constexpr double seekDuration = 0.5; // seconds
    constexpr double frameTime = 1.0 / 60.0;

    if (seekProgress < 1.0)
    {
        seekProgress += frameTime / seekDuration;
        seekProgress = juce::jmin (seekProgress, 1.0);

        displayedTime = juce::jmap (
                seekProgress,
                startTime,
                targetTime
        );
    }
    else
    {
        // Normal behavior: follow transport
        displayedTime = audioEngine.getCurrentPosition();
    }
    repaint();
}
