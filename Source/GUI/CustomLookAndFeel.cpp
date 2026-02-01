//
// Created by Javier Sauceda on 1/31/26.
//
#include "CustomLookAndFeel.h"
#include <GLOBAL_CONSTANTS.h>

//overriding the default way to draw buttons
void CustomLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown) {
    auto cornerSize = LyreGlobals::CORNER_ROUNDNESS; // Set your desired corner radius
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f, 0.5f);

    juce::Colour colour;

    if (shouldDrawButtonAsDown)
        colour = backgroundColour.darker(0.5f);
    else if (shouldDrawButtonAsHighlighted)
        colour = backgroundColour.brighter(0.2f);
    else
        colour = backgroundColour;

    g.setColour(colour);
    g.fillRoundedRectangle(bounds, cornerSize);

// Note: The outline colour is often tied to ComboBox::outlineColourId in the default L&F
    g.setColour(button.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, cornerSize, 1.0f);
}

CustomLookAndFeel::CustomLookAndFeel()
{
    setColour(juce::TextButton::buttonColourId,
              juce::Colour(0xff2d6cdf));

    setColour(juce::ComboBox::outlineColourId,
              juce::Colours::black.withAlpha(0.4f));
}
