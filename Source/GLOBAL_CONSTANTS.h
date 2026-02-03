//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace LyreGlobals{
    constexpr float CORNER_ROUNDNESS = 10.0f;
    const float WFM_CORNER_ROUNDNESS = CORNER_ROUNDNESS;
    constexpr int BORDER_THICKNESS = 1;
    constexpr int BORDER_DIST_X = 2;
    constexpr int BORDER_DIST_Y = 5;

    //Controls
    const juce::Colour SLIDERKNOB_COLOR = juce::Colours::pink;
    const juce::Colour BUTTON_COLOR = juce::Colours::darkblue;

    //main application background
    const juce::Colour MAIN_COMP_BCK_COLOR = juce::Colour::fromString("0xffe3e3e3");

    //waveform background
    const std::string WFM_BCK_COLOR_STR = "0xffffffff";
    const juce::Colour WFM_BCK_COLOR = juce::Colour::fromString(WFM_BCK_COLOR_STR);
    const std::string WFM_COLOR_STR = "0xff282828";
    const juce::Colour WFM_COLOR = juce::Colour::fromString(WFM_COLOR_STR);

    //Playhead
    const std::string PLAY_HEAD_COLOR_STR = "0xff000000";
    const juce::Colour PLAY_HEAD_COLOR = juce::Colour::fromString(PLAY_HEAD_COLOR_STR);
    constexpr int PLAY_HEAD_THICKNESS = 3;



    //Playback Controls
    const std::string PLAYBACK_CTRLS_BKG_COLOR_STR = "0xff000000";
    const juce::Colour PLAYBACK_CTRLS_BKG_COLOR = juce::Colour::fromString(PLAYBACK_CTRLS_BKG_COLOR_STR).brighter(0.2f);

}