//
// Created by Javier Sauceda on 2/11/26.
//
#pragma once
#include "State/AppState.h"
#include "Audio/AudioEngine.h"
#include "Audio/NoteAnalyzer.h"

//defining our start playback mode
enum class StartPlaybackMode {
	fromMarker,
	fromCurrentPosition,
	fromBeginning,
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
 * This class handles all interactions/requests between the UI and the data structures and audio engine
 */
class AppController : public juce::ChangeListener,
public juce::Timer,
public juce::ChangeBroadcaster
{
public:
	AppController(AppState& state, AudioEngine& engine, NoteAnalyzer& analyzer, juce::ApplicationCommandManager& commandManager) :
		appState(state), audioEngine(engine), noteAnalyzer(analyzer), themeSettings(appState.getThemeSettings()), appCommandManager(commandManager)  {
		audioEngine.addChangeListener(this);
		applyAudioSettings();
		startTimerHz(30);
	}
	//Handling-type functions
	void timerCallback() override;
	void changeListenerCallback(juce::ChangeBroadcaster* broadcaster) override;

	//User interaction intent-functions
	void playBtnPressed() const;
	void stopBtnPressed() const;
	void pauseBtnPressed() const;
	void volumeSliderChanged(double newValue) const;
	void timeLabelEdited(const juce::String& newTime) const;

	void loadFile();                       // asks with a file chooser
	bool loadFile(const juce::File& file); // loads directly; false if it can't be read
	/** Closes the loaded file and returns the app to its empty state. */
	void closeFile();

	//==== Piano keyboard / note analysis / preview tone ====
	bool getPianoVisible() const { return appState.getPianoVisible(); }
	void setPianoVisible(bool visible);
	/** Analyse the window centred at `timeSeconds` (latest request wins; runs in the background). */
	/** While paused the DSP pass uses a longer, more precise window. */
	void requestNoteAnalysis(double timeSeconds) { noteAnalyzer.requestAnalysis(timeSeconds, !audioEngine.isPlaying()); }
	// Neural (Basic Pitch) detection: whole-file pass, used for the keys once ready.
	bool getNeuralDetection() const { return appState.getNeuralDetection(); }
	void setNeuralDetection(bool enabled);
	BasicPitch::Status getNeuralStatus() const { return noteAnalyzer.getNeuralStatus(); }
	float getNeuralProgress() const { return noteAnalyzer.getNeuralProgress(); }
	juce::String getNeuralError() const { return noteAnalyzer.getNeuralError(); }
	bool isUsingNeuralDetection() const { return noteAnalyzer.isUsingNeural(); }
	bool getNoteAnalysisFrame(NoteAnalysisFrame& out) const { return noteAnalyzer.getLatestFrame(out); }
	NoteAnalysisSettings getNoteAnalysisSettings() const { return noteAnalyzer.getSettings(); }
	/** Hand-tuned settings (marks the preset as custom if detection parameters changed). */
	void setNoteAnalysisSettings(const NoteAnalysisSettings& settings);
	bool getStaffVisible() const { return appState.getStaffVisible(); }
	void setStaffVisible(bool visible) { appState.setStaffVisible(visible); sendChangeMessage(); }
	int getPianoPanelHeight() const { return appState.getPianoPanelHeight(); }
	void setPianoPanelHeight(int height) { appState.setPianoPanelHeight(height); }
	int getControlsHeight() const { return appState.getControlsHeight(); }
	void setControlsHeight(int height) { appState.setControlsHeight(height); }
	bool getSpectrumLineVisible() const { return noteAnalyzer.getSettings().showSpectrumLine; }
	void setSpectrumLineVisible(bool visible);
	NotePreset getNotePreset() const { return noteAnalyzer.getPreset(); }
	void setNotePreset(NotePreset preset);

	void previewNoteOn(int midiNote) { audioEngine.previewNoteOn(midiNote); }
	void previewNoteOff(int midiNote) { audioEngine.previewNoteOff(midiNote); }
	void previewAllNotesOff() { audioEngine.previewAllNotesOff(); }
	bool isPreviewNoteDown(int midiNote) const { return audioEngine.isPreviewNoteDown(midiNote); }
	// Playback speed (time-stretch, pitch preserved). 1 = original.
	double getPlaybackSpeed() const { return appState.getPlaybackSpeed(); }
	void setPlaybackSpeed(double speed);

	float getPreviewVolume() const { return appState.getPreviewVolume(); }
	void setPreviewVolume(float volume01);
	bool getDuckingEnabled() const { return appState.getDuckingEnabled(); }
	void setDuckingEnabled(bool enabled);
	bool getLimiterEnabled() const { return appState.getLimiterEnabled(); }
	void setLimiterEnabled(bool enabled);
	float getLimiterReductionDb() const { return audioEngine.getLimiterReductionDb(); }

	FollowMode getFollowMode() const { return appState.getFollowMode(); }
	void setFollowMode(FollowMode mode) { appState.setFollowMode(mode); }
	bool keyPressHandler(const juce::KeyPress& k);
	bool keyStateChanged(bool isKeyDown);
	/** Keyboard scrubbing scale, from the view: a tap moves one `stepSeconds` (a ruler tick), holding
	    glides at a speed proportional to the visible span. WaveformDisplay keeps it current. */
	void setScrubScale(double stepSeconds, double visibleSeconds);
	bool isKeyboardScrubbing() const { return keyboardScrubbing; }
	void pausePlayback() const;
	void stopPlayback() const;
	void startPlayback() const;
	void spaceBarPressed() const;

	//Mouse-driven scrubbing (used by WaveformDisplay). Encapsulates the same
	//pause-if-playing / enter-Scrubbing-mode / resume-if-was-playing protocol
	//that keyboard scrubbing below already goes through, so there's a single
	//place that owns what "scrubbing" means.
	void beginMouseScrub(double timeSeconds);
	void updateMouseScrub(double timeSeconds);
	void endMouseScrub(double timeSeconds);

	void resetPlaybackPosition() const;
	void togglePlayback() const;
	void setPlayheadMode(PlayheadMode mode);

	PlayheadMode getPlayheadMode()			const { return playheadMode; }
	PlaybackState getPlaybackState()		const { return audioEngine.getPlaybackState(); }

	//returns the playback position in seconds
	double getPlaybackPosition()			const { return audioEngine.getPlaybackPositionSeconds(); }
	double getLastPlaybackPosition()		const { return lastClickedPlaybackPosition; }
	double getLoadedFileLengthSeconds()		const { return appState.getLoadedFileLengthSeconds();}
	double getVisualPlaybackPosition()		const { return visualPlaybackPosition; }
	/**
	 * Advances the on-screen playhead while following the transport. Call once per display frame
	 * with the vblank timestamp (WaveformDisplay does); the 30 Hz timer calls it without one as a
	 * fallback when no frames arrive (e.g. window hidden). Produces smooth, monotonic motion:
	 * advances by exactly one frame period per frame and gently corrects toward the engine's
	 * estimate, snapping only on real jumps (seek, loop wrap).
	 */
	void updateVisualPlayhead(double frameTimestampSeconds = -1.0);
	bool   getLoadedFileFlag()				const { return appState.getFileLoadedFlag();}
	bool   getLoopingFlag()					const { return isLooping; }
	double getLoopStartPosition()			const { return loopStartPosition;}
	double getLoopEndPosition()				const { return loopEndPosition;}
	bool   hasLoopRegion()					const { return loopEndPosition > loopStartPosition; }


	PlayheadMode previousMode{ PlayheadMode::FollowingTransport };
	PlayheadMode playheadMode{ PlayheadMode::FollowingTransport };

	/**
	 * Sets the application state's visual position variable to the value give.
	 * Does NOT affect playback directly.
	 * @param position The VISUAL playback position to store in our app state
	 */
	void setVisualPlaybackPosition(double position) { visualPlaybackPosition = position; }

	/**
	 *Sets the actual playback position by making a call to the audio engine.
	 * @param position The position to request playback from.
	 */
	void requestPlaybackPosition	(double position) const;
	void setLastPlaybackPosition	(const double position) {lastClickedPlaybackPosition = position;};
	void setStartPlaybackMode		(const StartPlaybackMode mode){startPlaybackMode = mode;};
	void setLoopStartPosition		(const double position){loopStartPosition = position;};
	void setLoopEndPosition			(const double position){loopEndPosition = position;};
	void setLoopingFlag				(const bool flag){isLooping = flag;};
	void toggleLoopingFlag			(){isLooping = !isLooping;};
	//Sets both loop edges at once (any order); clamps to the file and enforces a minimum length.
	void setLoopRegion(double start, double end);
	//Removes the loop region and turns looping off.
	void clearLoopRegion();
	//Puts the loop region at its default spot (start of the file) with looping off.
	//Called on file load so the loop handles are always visible.
	void resetLoopRegion();
	//Moves the region to start at newStart, keeping its length and staying inside the file.
	void moveLoopRegion(double newStart);

	void setDarkTheme()
	{
		auto& t = themeSettings;

		t.setName("Dark");

		t.setPrimary   (juce::Colour(0xff1e1e1e)); // main panels
		t.setSecondary (juce::Colour(0xff2a2a2a)); // secondary panels
		t.setBackground(juce::Colour(0xff121212)); // app background

		t.setText      (juce::Colours::white.withAlpha(0.9f));
		t.setAccent    (juce::Colour(0xff3a86ff)); // soft blue

		t.setPlaybackBackground(juce::Colour(0xff181818));

		t.setWaveformBackground(juce::Colour(0xff101010));
		t.setWaveform          (juce::Colour(0xff4cc9f0)); // cyan-ish waveform

		t.setPlayhead          (juce::Colour(0xffff006e)); // pink/red for visibility
	}

	void setLightTheme()
	{
		auto& t = themeSettings;

		t.setName("Light");

		t.setPrimary   (juce::Colour(0xfff5f5f5)); // main panels
		t.setSecondary (juce::Colour(0xffe8e8e8)); // secondary panels
		t.setBackground(juce::Colour(0xffffffff)); // app background

		t.setText				  (juce::Colour(0xff111111));
		t.setAccent				(juce::Colour(0xff3a86ff)); // same accent for consistency

		t.setPlaybackBackground(juce::Colour(0xfff0f0f0));

		t.setWaveformBackground(juce::Colour(0xfffafafa));
		t.setWaveform          (juce::Colour(0xff4361ee)); // deeper blue

		t.setPlayhead          (juce::Colour(0xffd90429)); // strong red
	}

private:
	/** Pushes the AppState audio settings (preview volume, ducking, limiter, preset) to the engine/analyzer. */
	void applyAudioSettings();
	//Keeping track of the internal restart request. May not need the AppState one.
	void updateScrubKeys(bool rewindDown, bool forwardDown);
	void stepKeyboardScrub(int direction);
	bool restartRequested				= false;
	bool keyboardScrubbing				= false;
	bool fastForwardKeyDown				= false;
	bool rewindKeyDown					= false;
	bool isLooping						= false;
	bool insideLoopRegion				= false;
	bool smoothLooping					= true;
	bool scrubWasPlaying				= false; // was audio playing when a mouse scrub began
	int lastPressedDirection			= 0; // -1 = rewind, +1 = forward
	int  scrubDirection					= 0;
	double scrubStepSeconds				= 0.1;  // one ruler tick at the current zoom
	double scrubHoldSpeed				= 2.0;  // seconds of audio per second while a key is held (full speed)
	double scrubTargetPosition			= 0.0;  // where the scrub is heading; the playhead eases toward it
	double scrubSettleUntilSeconds		= -1.0; // after release: keep easing into the committed spot until then
	double scrubKeyDownSeconds			= 0.0;  // when the current direction's key went down (hi-res clock)

	double visualPlaybackPosition		=  0.0;
	double lastVisualUpdateSeconds		=  0.0; // hi-res clock time of the last update
	double lastFrameTimestampSeconds	= -1.0; // display clock time of the last frame-driven update
	double lastFrameDrivenUpdateSeconds	= -1.0; // hi-res clock time of the last frame-driven update
	double lastClickedPlaybackPosition	= -1.0;
	// No region until the user makes one (start == end means "no loop region").
	double loopStartPosition			= 0.0;
	double loopEndPosition				= 0.0;

	//defaulting to "from current position"
	StartPlaybackMode startPlaybackMode{StartPlaybackMode::fromCurrentPosition};



	AppState& appState;
	AudioEngine& audioEngine;
	NoteAnalyzer& noteAnalyzer;
	ThemeSettings themeSettings;
	juce::ApplicationCommandManager& appCommandManager;


	//Keyboard bindings
	int togglePlaybackKey = juce::KeyPress::spaceKey;
	int customFastForwardKey = juce::KeyPress::rightKey;
	int customRewindKey = juce::KeyPress::leftKey;

	//File chooser
	std::unique_ptr<juce::FileChooser> chooser;


};
