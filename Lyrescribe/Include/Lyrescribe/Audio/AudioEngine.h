#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "Audio/WaveformPeaks.h"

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

//AudioEngine listens to changes in state only. One direct call to restart from playback buttons.
/**
 * This class just wraps around JUCE's audio processing.
 */
class AudioEngine : public juce::AudioAppComponent,
	//private juce::Timer,
	private juce::ChangeListener,
	public juce::ChangeBroadcaster {
public:
	//this method gets called, takes a reference to the waveform peaks and format manager
	explicit AudioEngine(WaveformPeaks& peaksIn,
		juce::AudioFormatManager& formatManagerIn) :
		waveformPeaks(peaksIn),
		formatManager(formatManagerIn) {
		//0 audio inputs, 2 audio outputs
		setAudioChannels(0, 2);

		//passing our Component object as a listener to respond
		//the class constructor must inherit from change listener for this to work
		transportSource.addChangeListener(this);
		transportSource.setGain(1);

	}

	//destructor for removing listener
	~AudioEngine() override {
		transportSource.removeChangeListener(this);
		shutdownAudio();
	}

	//! [prepareToPlay]
	void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;

	//! [getNextAudioBlock]
	void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

	//! [releaseResources]
	void releaseResources() override;


	//Getters===========================================================
	double          getFileLengthInSeconds() const { return transportSource.getLengthInSeconds(); }
	juce::String    getFileName() const { return fileName; }
	/** e.g. "*.wav;*.aiff;*.flac;*.mp3..." - every format the format manager can decode. */
	juce::String    getSupportedFileWildcard() const { return formatManager.getWildcardForAllFormats(); }
	double          getPlaybackPositionSeconds() const;
	bool            isPlaying() const { return transportSource.isPlaying(); }
	//Setters===========================================================
	bool            setPlaybackPositionSeconds(double time);
	void            setVolume(float requestedVolume);


	/**
	 * @param file the file to load
	 * @return Returns true if the file was loaded correctly.
	 */
	bool loadFile(const juce::File& file);

	/**
	* Starts playback from current playback position.
	*/
	void requestStart();

	/**
	* Stops playback and sets playback location to 0.
	*/
	void requestStop();

	PlaybackState getPlaybackState() const { return playbackState; }

	/** Releases the current file completely (see the comment in AudioEngine.cpp). */
	void unloadFile();




private:
	void changeListenerCallback(juce::ChangeBroadcaster*) override;
	PlaybackState playbackState{ PlaybackState::Stopped };



	//Playback operations
	void stopPlayback();
	void startPlayback();

	WaveformPeaks& waveformPeaks;
	juce::AudioFormatManager& formatManager;

	//Creating the reader that will read from format manager
	std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

	//initializing our transport source object. Allows manipulating playback state.
	/**
	 * Allows manipulating the playback state
	 */
	juce::AudioTransportSource transportSource;


	//internal variables
	double fileLengthInSeconds = 0.0;
	juce::String fileName = "";
	bool fileLoaded = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)
};
