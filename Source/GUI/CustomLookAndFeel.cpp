//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include "CustomLookAndFeel.h"
#include "/Users/javiersauceda/source/repos/cpp/Lyrescribe/Source/GLOBAL_CONSTANTS.h"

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
/*
void CustomLookAndFeel::drawLinearSlider(
        juce::Graphics& g,
        int x, int y, int width, int height,
        float sliderPos,
        float minSliderPos,
        float maxSliderPos,
        const juce::Slider::SliderStyle,
        juce::Slider& slider)
{
    auto track = juce::Rectangle<float>(x, y + height * 0.5f - 2.0f, width, 4.0f);
    float knobHeight = 12.0f, knobWidth = 16.0f;


    g.setColour (LyreGlobals::PLAYBACK_CTRLS_BKG_COLOR.brighter(0.4f));
    g.fillRoundedRectangle(track,3);

    g.setColour (LyreGlobals::SLIDERKNOB_COLOR);
    const float halfW = knobWidth  * 0.5f;
    const float halfH = knobHeight * 0.5f;

    juce::Rectangle<float> knob;

    if (slider.isHorizontal())
    {
        knob = juce::Rectangle<float>(
                sliderPos - halfW,
                track.getCentreY() - halfH,
                knobWidth,
                knobHeight
        );
    }
    else // vertical
    {
        knob = juce::Rectangle<float>(
                track.getCentreX() - halfW,
                sliderPos - halfH,
                knobWidth,
                knobHeight
        );
    }

    g.fillRoundedRectangle (knob, 5.0f);
}
*/

int CustomLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
return 8; // Adjust size as needed
}

void CustomLookAndFeel::drawLinearSliderThumb(
        juce::Graphics& g,
        int x, int y, int width, int height,
        float sliderPos,
        float minSliderPos,
        float maxSliderPos,
        const juce::Slider::SliderStyle style,
        juce::Slider& slider)
{
    auto thumbBounds = juce::Rectangle<int>(width, height).toFloat();

    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(thumbBounds, 3.0f); // Your custom roundness!
}

void CustomLookAndFeel::drawLabel(juce::Graphics &g, juce::Label &label) {
    auto bounds = label.getLocalBounds().toFloat();

    // Background
    g.setColour (LyreGlobals::PLAYBACK_CTRLS_BKG_COLOR);
    g.fillRoundedRectangle (bounds, LyreGlobals::CORNER_ROUNDNESS);

    // Outline
    g.setColour (label.findColour (juce::Label::outlineColourId));
    g.drawRoundedRectangle (bounds.reduced (0.5f), LyreGlobals::CORNER_ROUNDNESS, 1.0f);

    // Text
    g.setColour (label.findColour (juce::Label::textColourId));
    g.setFont (label.getFont());

    g.drawFittedText (label.getText(),
                      label.getLocalBounds(),
                      label.getJustificationType(),
                      1);
}


CustomLookAndFeel::CustomLookAndFeel()
{
    setColour(juce::TextButton::buttonColourId,
              juce::Colour(0xff559dc1));

    setColour(juce::ComboBox::outlineColourId,
              juce::Colours::black.withAlpha(0.4f));

    setColour(juce::Label::outlineColourId,
              LyreGlobals::PLAYBACK_CTRLS_BKG_COLOR);

    setColour(juce::Label::backgroundColourId,
              juce::Colours::green);

    setColour(juce::Label::textColourId,
              juce::Colours::purple);

    setColour(juce::Slider::textBoxOutlineColourId,
              juce::Colours::blue);

    setColour(juce::Slider::textBoxBackgroundColourId,
              juce::Colours::green);
}
