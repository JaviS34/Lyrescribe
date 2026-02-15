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
    Starting,
    Playing,    //actual state
    Pausing,
    Paused,     //actual state
    Stopping,
    Stopped,    //actual state
};

/**
 * Playhead modes to choose from.
 */
enum class PlayheadMode{
    FollowingTransport, //the playhead follows the current playback position.
    AnimatingSeek, //the playhead is animating a movement (TODO check if truly needed)
    Scrubbing //the playhead is moving without changing the playback position
};


/**
 * This class serves as the middle man between user requests GUI/UI and
 * actual actions performed.
 */
class ApplicationState: public juce::ChangeBroadcaster
{
public:
    ApplicationState(){}

    //Getters===================================================
    bool            getFileLoadedFlag()         const {return fileLoadedCorrectly;}
    double          getLoadedFileLengthSeconds()const {return loadedFileLength;}
    juce::String    getLoadedFileName()         const {return fileName;}
    bool            getRestartPlaybackFlag()    const {return restartRequested;}
    double          getVisualPlaybackPosition() const {return displayedPositionSeconds;}
    double          getPlaybackPosition()       const {return actualPlaybackPosition;}

    PlaybackState   getPlaybackState()          const {return playbackState;}
    PlayheadMode    getPlayheadMode()           const {return playheadMode;}
    int             getScrubDirection()         const {return scrubDirection;}
    bool            getWantsPlayback()          const {return wantsPlayback;}

    //Setters===================================================
    void setPlaybackState          (PlaybackState newPlaybackState);
    void setPlayheadMode           (PlayheadMode mode);
    void setScrubDirection         (int direction){scrubDirection = direction;}
    void setWantsPlayback          (bool want){wantsPlayback = want;}
    void setRestartPlaybackFlag    (bool restartFlag);
    void setFileLoadedFlag         (bool fileLoaded);
    void setLoadedFileName         (juce::String fileName);
    void setLoadedFileLength       (double length){loadedFileLength = length;}
    void setVisualPlaybackPosition (double seconds){displayedPositionSeconds = seconds;}
    void setPlaybackPosition       (double playbackPosition){actualPlaybackPosition = playbackPosition;}


private:
    /**
     * @brief The name of the file currently loaded. Equals "" if no file has been loaded.
     */
    juce::String fileName = "";
    bool fileLoadedCorrectly = false;
    double loadedFileLength = 0.0;
    bool restartRequested = false;


    //=============TODO evaluate whether these should belong in the ValueTree
    //Intent
    bool wantsPlayback = false;
    //Interaction
   // bool isPreviewing = false;
   // bool isDraggingPlayhead = false;
   // bool isFastSeeking = false;

    //Timeline
    double displayedPositionSeconds = 0.0;
    double actualPlaybackPosition = 0.0;

    //instantiating our enum for our main file with stopped
    PlaybackState playbackState {PlaybackState::Stopped};
    PlayheadMode playheadMode   {PlayheadMode::FollowingTransport};

    int scrubDirection = 0;//-1 for left, 1 for right

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApplicationState)

};
