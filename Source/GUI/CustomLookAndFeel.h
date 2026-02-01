//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel();
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;
/*
    void drawLinearSlider(
            juce::Graphics& g,
            int x, int y, int width, int height,
            float sliderPos,
            float minSliderPos,
            float maxSliderPos,
            const juce::Slider::SliderStyle,
            juce::Slider& slider) override;
            */

    void drawLabel (juce::Graphics&,
                    juce::Label&) override;

    //Slider overriding

    int getSliderThumbRadius(juce::Slider& slider) override;
    void drawLinearSliderThumb(
            juce::Graphics& g,
            int x, int y, int width, int height,
            float sliderPos,
            float minSliderPos,
            float maxSliderPos,
            const juce::Slider::SliderStyle style,
            juce::Slider& slider) override;

};

