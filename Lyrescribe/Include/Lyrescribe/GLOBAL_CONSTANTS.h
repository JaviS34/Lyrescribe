//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace LyreGlobals{
    //Layout=============================================================================
    static constexpr float CORNER_ROUNDNESS = 5.0f;
    static constexpr float WFM_CORNER_ROUNDNESS = CORNER_ROUNDNESS;
    static constexpr unsigned int BORDER_THICKNESS = 1;
    static constexpr unsigned int BORDER_DIST_X = 2;
    static constexpr unsigned int BORDER_DIST_Y = 5;

    //Controls===========================================================================
    const juce::Colour SLIDERKNOB_COLOR               = juce::Colours::pink;
    const juce::Colour BUTTON_COLOR                   = juce::Colours::darkgrey;

    //Main application background========================================================
    const juce::Colour MAIN_COMP_BCK_COLOR            = juce::Colour::fromString("0xffe3e3e3");

    //Waveform background================================================================
    const std::string WFM_BCK_COLOR_STR               = "0xffffffff";
    const juce::Colour WFM_BCK_COLOR                  = juce::Colour::fromString(WFM_BCK_COLOR_STR);
    const std::string WFM_COLOR_STR                   = "0xff282828";
    const juce::Colour WFM_COLOR                      = juce::Colour::fromString(WFM_COLOR_STR);

    //Playhead===========================================================================
    const std::string PLAY_HEAD_COLOR_STR             = "0xff000000";
    const juce::Colour PLAY_HEAD_COLOR                = juce::Colour::fromString(PLAY_HEAD_COLOR_STR);
    static constexpr int PLAY_HEAD_THICKNESS          = 3;


    //Playback Controls======================================================================
    const std::string PLAYBACK_CTRLS_BKG_COLOR_STR    = "0xff000000";
    const juce::Colour PLAYBACK_CTRLS_BKG_COLOR       = juce::Colour::fromString(PLAYBACK_CTRLS_BKG_COLOR_STR).brighter(0.2f);
    const juce::Colour TIME_LABEL_COLOR_SCRUB         = juce::Colours::darkgreen;
    const juce::Colour TIME_LABEL_COLOR_EDITING       = juce::Colours::darkred;
    const juce::Colour TIME_LABEL_COLOR               = juce::Colours::darkgreen;

    constexpr int  TIME_LABEL_SIZE                    = 20 ;
    constexpr int  TIME_LABEL_EDITING                 = TIME_LABEL_SIZE + 3;


    //Controls' values
    constexpr double SCRUB_DISCRETE_DURATION = 0.330;


}