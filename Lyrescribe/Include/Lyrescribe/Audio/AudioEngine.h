#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "Audio/WaveformPeaks.h"
#include "Audio/PeakLimiter.h"
#include "Audio/PreviewSynth.h"
#include "Audio/TimeStretcher.h"

#include <atomic>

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
	/**
	 * Playback position estimated for *right now*, for smooth on-screen motion. The transport's
	 * own position only advances once per audio buffer (uneven steps); this extrapolates from
	 * the last buffer's (position, time) pair with a high-resolution clock. Message thread only.
	 */
	double          getEstimatedPlaybackPositionSeconds() const;
	bool            isPlaying() const { return transportSource.isPlaying(); }
	//Setters===========================================================
	bool            setPlaybackPositionSeconds(double time);
	/** Playback speed (0.25..2), pitch preserved. 1 = untouched original. */
	void            setPlaybackSpeed(double speed) { timeStretcher.setSpeed(speed); }
	double          getPlaybackSpeed() const { return timeStretcher.getSpeed(); }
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

	//==== Output stage: music -> ducking -> + preview tone -> peak limiter ====
	void  previewNoteOn(int midiNote)            { previewSynth.noteOn(midiNote); }
	void  previewNoteOff(int midiNote)           { previewSynth.noteOff(midiNote); }
	void  previewAllNotesOff()                   { previewSynth.allNotesOff(); }
	bool  isPreviewNoteDown(int midiNote) const  { return previewSynth.isNoteDown(midiNote); }
	void  setPreviewVolume(float volume01)       { previewSynth.setVolume(volume01); }
	/** Lower the music while a preview note sounds. */
	void  setDuckingEnabled(bool enabled)        { duckingEnabled.store(enabled, std::memory_order_relaxed); }
	/** Peak limiter on the final output: nothing can clip, whatever the volumes. */
	void  setLimiterEnabled(bool enabled)        { limiterEnabled.store(enabled, std::memory_order_relaxed); }
	/** How much the limiter is turning the output down right now (dB, >= 0), for a meter. */
	float getLimiterReductionDb() const          { return limiterReductionDb.load(std::memory_order_relaxed); }

	static constexpr float duckDepthDb = -10.0f;
	static constexpr double duckAttackSeconds = 0.03, duckReleaseSeconds = 0.3;
	static constexpr float limiterCeilingDb = -0.5f;




private:
	//==== Playhead clock: written by the audio thread once per buffer, read by the UI ====
	// Single-writer seqlock: odd sequence = write in progress; readers retry on a change.
	std::atomic<juce::uint32> clockSequence { 0 };
	std::atomic<double> clockPositionSeconds { 0.0 };
	std::atomic<double> clockTimeSeconds { 0.0 };
	// Set by the message thread on seek/start/stop/load: the last buffer's sample no longer
	// describes the transport, so readers fall back to the transport until the next buffer.
	std::atomic<bool> clockStale { true };
	void markClockStale() { clockStale.store(true, std::memory_order_release); }

	void changeListenerCallback(juce::ChangeBroadcaster*) override;
	PlaybackState playbackState{ PlaybackState::Stopped };

	//==== Output stage (audio thread state) ====
	PreviewSynth previewSynth;
	TimeStretcher timeStretcher;
	// Where a seek asked to be, until the audio thread has re-aligned the stretcher to it.
	std::atomic<double> pendingPositionSeconds { 0.0 };
	std::atomic<double> clockSpeed { 1.0 };
	PeakLimiter limiter;
	std::atomic<bool> duckingEnabled { true }, limiterEnabled { true };
	std::atomic<float> limiterReductionDb { 0.0f };
	float duckGain = 1.0f, duckAttackCoeff = 0.0f, duckReleaseCoeff = 0.0f;
	bool previewSounding = false; // previous block: a preview voice was active
	double deviceSampleRate = 44100.0;



	void renderOutputStage(const juce::AudioSourceChannelInfo& info);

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
