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
enum class PlayheadMode {
	FollowingTransport, //the playhead follows the current playback position.
	AnimatingSeek, //the playhead is animating a movement (TODO check if truly needed)
	Scrubbing //the playhead is moving without changing the playback position
};


/**
 * This class serves as the middle man between user requests GUI/UI and
 * actual actions performed.
 */
class ApplicationState : public juce::ChangeBroadcaster, private juce::ValueTree::Listener
{
public:

	ApplicationState(); //defining a constructor with no arguments - fresh state


	juce::ValueTree getState()                  const { return appTreeState; }


	// ===== Getters =====
	bool getFileLoadedFlag() const;
	juce::String getLoadedFileName() const;
	double getLoadedFileLengthSeconds() const;
	double getVisualPlaybackPosition() const;
	double getPlaybackPosition() const;
	PlaybackState getPlaybackState() const;
	PlayheadMode getPlayheadMode() const;

	// ===== Setters =====
	void setFileLoadedFlag(bool);
	void setLoadedFileName(juce::String);
	void setLoadedFileLength(double);
	void setVisualPlaybackPosition(double);
	void setPlaybackPosition(double);
	void setPlaybackState(PlaybackState);
	void setPlayheadMode(PlayheadMode);

	/*
	//Getters===================================================
	bool            getFileLoadedFlag()         const {return fileLoadedCorrectly;}
	double          getLoadedFileLengthSeconds()const {return loadedFileLength;}
	juce::String    getLoadedFileName()         const {return fileName;}
	double          getVisualPlaybackPosition() const {return displayedPositionSeconds;}
	double          getPlaybackPosition()       const {return actualPlaybackPosition;}
	//juce::ValueTree getState()                  const {return appTreeState; }

	PlaybackState   getPlaybackState()          const {return playbackState;}
	PlayheadMode    getPlayheadMode()           const {return playheadMode;}
	int             getScrubDirection()         const {return scrubDirection;}

	//Setters===================================================
	void setPlaybackState          (PlaybackState newPlaybackState);
	void setPlayheadMode           (PlayheadMode mode);
	void setScrubDirection         (const int direction){scrubDirection = direction;}
	void setFileLoadedFlag         (bool fileLoaded);
	void setLoadedFileName         (juce::String fileName);
	void setLoadedFileLength       (const double length){loadedFileLength = length;}
	void setVisualPlaybackPosition (const double seconds){displayedPositionSeconds = seconds;}
	void setPlaybackPosition       (const double playbackPosition){actualPlaybackPosition = playbackPosition;}

	*/

private:
	/**
	 * @brief The name of the file currently loaded. Equals "" if no file has been loaded.
	 */
	 // juce::String fileName = "";
	 //bool fileLoadedCorrectly = false;
	 //double loadedFileLength = 0.0;
	 //bool restartRequested = false;


	 //===========Value Tree===================
	void initializeDefaults();

	void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) override;


	//Timeline
	//double displayedPositionSeconds = 0.0;
	//double actualPlaybackPosition = 0.0;

	//instantiating our enum for our main file with stopped
	PlaybackState playbackState{ PlaybackState::Stopped };
	PlayheadMode playheadMode{ PlayheadMode::FollowingTransport };
	//This should never be called from the audio engine as it isn't RT safe
	juce::ValueTree appTreeState;

	int scrubDirection = 0;//-1 for left, 1 for right

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApplicationState)

};
