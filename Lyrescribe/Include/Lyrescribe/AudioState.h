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


//creating an enum for the state of the audio file
enum class PlaybackState {

    //continous verb forms are requests, the others are    actual condition (except for playing)
    Starting,   //request
    Playing,    //actual state
    
    Pausing,    //request
    Paused,     //actual state

    Stopping,   //request
    Stopped,    //actual state
};


class AudioState: public juce::ChangeBroadcaster
{
public:
    AudioState(){

    }

    bool  getFileLoadedFlag() const {return fileLoadedCorrectly;}
    bool  getRestartPlaybackFlag() const {return restartRequested;}
    
    //handling callbacks
  //  void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    //Audio Transport Wrapper Functions
    //double getCurrentPosition() const; //const means it won't modify position
    //void   setPosition(double seconds);
    //double getTotalLength() const;
    //bool   isPlaying() const;

    PlaybackState getPlaybackState();
    //
    void changePlaybackState(PlaybackState newPlaybackState);
    /**
     * @brief The name of the file currently loaded. Equals "" if no file has been loaded.
     */
    juce::String fileName = "";



private:
    //allowing only AudioEngine to be able to access these methods, since only it should write them.
    friend class AudioEngine;
    void setRestartPlaybackFlag(bool restartFlag);
    void setFileLoadedFlag(bool fileLoaded);
    void setLoadedFileName(juce::String fileName);
    //void updateTransportSourceState();
    //our restart flag
    bool restartRequested = false;
    bool fileLoadedCorrectly = false;
    bool isTimeShifting = false;
    
    //instantiating our enum for our main file with stopped
    PlaybackState playbackState{PlaybackState::Stopped};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioState)
    
};
