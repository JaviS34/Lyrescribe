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

namespace IDs
{
	const juce::Identifier themes{ "Themes" };
	const juce::Identifier settings{ "Settings" };
	const juce::Identifier currentTheme{ "currentTheme" };
	const juce::Identifier name{ "name" };
}

namespace ThemeIDs
{
	static const juce::Identifier theme{ "Theme" };
	static const juce::Identifier name{ "name" };
	static const juce::Identifier primary{ "primary" };
	static const juce::Identifier secondary{ "secondary" };
	static const juce::Identifier background{ "background" };
	static const juce::Identifier accent{ "accent" };
	static const juce::Identifier text{ "text" };
	static const juce::Identifier playbackBg{ "playbackBackground" };
	static const juce::Identifier waveformBg{ "waveformBackground" };
	static const juce::Identifier waveform{ "waveformColor" };
}


/**
 * This class serves as the middle man between user requests GUI/UI and
 * actual actions performed.
 */
class AppSettings : public juce::ChangeBroadcaster, private juce::ValueTree::Listener
{
public:

	AppSettings(); //defining a constructor with no arguments - fresh state


	juce::ValueTree getState()                  const { return appTreeState; }


	// ===== Getters =====
	bool getFileLoadedFlag() const;
	juce::String getLoadedFileName() const;
	double getLoadedFileLengthSeconds() const;


	// ===== Setters =====
	void setFileLoadedFlag(bool);
	void setLoadedFileName(juce::String);
	void setLoadedFileLength(double);



private:
	/**
	 * @brief The name of the file currently loaded. Equals "" if no file has been loaded.
	 */



	 //===========Value Tree===================
	void initializeDefaults();

	void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) override;


	//Timeline
	//double displayedPositionSeconds = 0.0;
	//double actualPlaybackPosition = 0.0;

	//instantiating our enum for our main file with stopped
	//PlaybackState playbackState{ PlaybackState::Stopped };
	//PlayheadMode playheadMode{ PlayheadMode::FollowingTransport };
	//This should never be called from the audio engine as it isn't RT safe
	juce::ValueTree appTreeState;


	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AppSettings)

};
