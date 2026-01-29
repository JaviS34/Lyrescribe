#include "GUI/Components/WaveformDisplay.h"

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
    audioEngine.getThumbnail().drawChannels (g,
                            thumbnailBounds,
                            0.0, // start time
                            audioEngine.getThumbnail().getTotalLength(), // end time
                            0.95f); // vertical zoom, leaving some padding




    //=========playhead================
    //length in seconds
    auto audioLength = (float) audioEngine.getThumbnail().getTotalLength();
    auto audioPosition = (float) audioEngine.getCurrentPosition();
    //percentage of file in seconds in scaled by our width, offset by out x coordinate
    auto drawPosition = (audioPosition / audioLength) * (float) thumbnailBounds.getWidth()
                        + (float) thumbnailBounds.getX();

    //g.drawLine(drawPosition, (float) thumbnailBounds.getY(), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);
    juce::Rectangle<int> playHeadAread (drawPosition,thumbnailBounds.getY(),2.0f,thumbnailBounds.getHeight());
    g.setColour(juce::Colours::darkorange);
    g.fillRoundedRectangle(thumbnailBounds.getIntersection(playHeadAread).toFloat(), cornerRoundness);

    //need to restore the original clip region
    g.restoreState();

}
