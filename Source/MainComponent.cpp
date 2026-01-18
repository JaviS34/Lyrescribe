#include "MainComponent.h"


//==============================================================================
MainComponent::MainComponent()
{
    setSize (720, 480);

}

MainComponent::~MainComponent()
{
}

//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    //g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    //g.fillAll(juce::Colour(0xff485685));
    g.fillAll(juce::Colour(colorAsSize));
    g.setFont (juce::FontOptions (25.0f));
    g.setColour (juce::Colours::white);
    g.drawText (currentSizeAsString, getLocalBounds(), juce::Justification::bottomLeft, false);//need to add margin
}

void MainComponent::resized()
{
    
    
    //weird color change
    //colorAsSize = 0xff000000 | ((int(float(getWidth())/(float(getParentWidth())/float(0x111))) << 3) | (int(float(getHeight())/(float(getParentWidth())/float(0x111))))<<6);
    //colorAsSize = 0xff000011;
    
    constexpr int maxW = 1512;
        constexpr int maxH = 982;

        uint8_t r = juce::jlimit (0, 255, (getWidth()  * 255) / maxW);
        uint8_t g = juce::jlimit (0, 255, (getHeight() * 255) / maxH);

        float aspect = float (getWidth()) / float (getHeight());
        float normAspect = juce::jlimit (0.0f, 1.0f, (aspect - 0.5f) / 2.0f);
        uint8_t b = uint8_t (normAspect * 255.0f);

        uint32_t rgb = (r << 16) | (g << 8) | b;
        colorAsSize = 0xff000000 | rgb;

        currentSizeAsString =
            "Size: " + juce::String (getWidth()) +
            " x " + juce::String (getHeight()) +
            "  RGB: 0x" +
            juce::String::toHexString (rgb).paddedLeft ('0', 6);

    

    // This is called when the MainComponent is resized.
    // If you add any child components, this is where you should
    // update their positions.
}
