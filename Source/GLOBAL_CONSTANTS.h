//
// Created by Javier Sauceda on 1/31/26.
//
#include <juce_gui_basics/juce_gui_basics.h>

namespace LyreGlobals{
    const float CORNER_ROUNDNESS = 5.0f;
    const float WFM_CORNER_ROUNDNESS = CORNER_ROUNDNESS;
    const uint BORDER_THICKNESS = 1;
    const uint BORDER_DIST_X = 2;
    const uint BORDER_DIST_Y = 5;

    //waveform background
    const std::string WFM_BCK_COLOR_STR = "0xffffffff";
    const juce::Colour WFM_BCK_COLOR = juce::Colour::fromString(WFM_BCK_COLOR_STR);
    const std::string WFM_COLOR_STR = "0xff282828";
    const juce::Colour WFM_COLOR = juce::Colour::fromString(WFM_COLOR_STR);

    //Playhead
    const std::string PLAY_HEAD_COLOR_STR = "0xff000000";
    const juce::Colour PLAY_HEAD_COLOR = juce::Colour::fromString(PLAY_HEAD_COLOR_STR);

    const int PLAY_HEAD_THICKNESS = 3;
    //main application background
    const juce::Colour MAIN_COMP_BCK_COLOR = juce::Colour::fromString("0xffe3e3e3");
}