#pragma once
//#include <juce_audio_basics/juce_audio_basics.h>
//#include <juce_audio_devices/juce_audio_devices.h>
//#include <juce_audio_formats/juce_audio_formats.h>
//#include <juce_audio_processors/juce_audio_processors.h>
//#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
//#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
//#include <juce_graphics/juce_graphics.h>
//#include <juce_gui_basics/juce_gui_basics.h>
//#include <juce_gui_extra/juce_gui_extra.h>



/**
 * Enum for the state of the audio file playback.
 */

enum class PlaybackState {

    //Continuous verb forms are requests, the others are    actual condition (except for playing)
    Starting,   //request
    Playing,    //actual state
    
    Pausing,    //request
    Paused,     //actual state

    Stopping,   //request
    Stopped,    //actual state
};

/**
 * Playhead modes to choose from.
 */
enum class PlayheadMode
{
    FollowingTransport,
    AnimatingSeek,
    Scrubbing
};

/**
 * This class serves as the middle man between user requests GUI/UI and
 * actual actions performed.
 */
class ApplicationState: public juce::ChangeBroadcaster
{
public:
    ApplicationState(){}

    bool  getFileLoadedFlag() const {return fileLoadedCorrectly;}
    bool  getRestartPlaybackFlag() const {return restartRequested;}

    PlaybackState getPlaybackState();
    double getLoadedFileLength(){return loadedFileLength;}
    //
    void changePlaybackState(PlaybackState newPlaybackState);
    juce::String getLoadedFileName(){return fileName;}

private:
    //allowing only AudioEngine to be able to access these methods, since only it should write them.
    friend class AudioEngine;
    void setRestartPlaybackFlag(bool restartFlag);
    void setFileLoadedFlag(bool fileLoaded);
    void setLoadedFileName(juce::String fileName);
    /**
     * @brief The name of the file currently loaded. Equals "" if no file has been loaded.
     */
    juce::String fileName = "";
    //void updateTransportSourceState();
    //our restart flag
    bool restartRequested = false;
    bool fileLoadedCorrectly = false;
    bool isTimeShifting = false;

    double loadedFileLength = 0.0;
    
    //instantiating our enum for our main file with stopped
    PlaybackState playbackState{PlaybackState::Stopped};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApplicationState)
    
};
