//
// Created by Javier Sauceda on 2/11/26.
//
#pragma once
#include "AppSettings.h"
#include "AudioEngine.h"

/**
 * This class handles all interactions/requests between the UI and the data structures and audio engine
 */
class AppController : public juce::ChangeListener, public juce::Timer, public juce::ChangeBroadcaster{
public:
	AppController(AppSettings& state, AudioEngine& engine, juce::ApplicationCommandManager& commandManager) :
		appState(state), audioEngine(engine), appCommandManager(commandManager) {
		audioEngine.addChangeListener(this);
		startTimerHz(30);
	}
	//Handling-type functions
	void timerCallback() override;
	void changeListenerCallback(juce::ChangeBroadcaster* broadcaster) override;

	//User interaction intent-functions
	void playBtnPressed();
	void stopBtnPressed();
	void pauseBtnPressed();
	void volumeSliderChanged(double newValue) const;

	void timeLabelEdited(const juce::String& newTime);
	//void waveformClicked    (double position);
	void loadFile();
	bool keyPressHandler(const juce::KeyPress& k);
	bool keyStateChanged(bool isKeyDown);

	void pausePlayback();
	void stopPlayback();
	void startPlayback();
	void resetPlaybackPosition();
	void togglePlayback();
	void setPlayheadMode(PlayheadMode mode);

	PlayheadMode getPlayheadMode() const { return playheadMode; }
	
	PlaybackState getPlaybackState() const { return audioEngine.getPlaybackState(); }

	double getPlaybackPosition() const { return audioEngine.getPlaybackPositionSeconds(); }
	double getVisualPlaybackPosition() const { return visualPlaybackPosition; }

	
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
	void requestPlaybackPosition(double position) const;

private:
	//Keeping track of the internal restart request. May not need the AppState one.
	void updateScrubState();
	bool restartRequested = false;
	bool wasPlaying = false;
	bool keyboardScrubbing = false;
	bool fastForwardKeyDown = false;
	bool rewindKeyDown = false;
	int lastPressedDirection = 0; // -1 = rewind, +1 = forward
	int  scrubDirection = 0;

	double visualPlaybackPosition = 0.0;



	AppSettings& appState;
	AudioEngine& audioEngine;
	juce::ApplicationCommandManager& appCommandManager;
	

	//Keyboard bindings
	int togglePlaybackKey = juce::KeyPress::spaceKey;
	int customFastForwardKey = juce::KeyPress::rightKey;
	int customRewindKey = juce::KeyPress::leftKey;

	//File chooser
	std::unique_ptr<juce::FileChooser> chooser;


};