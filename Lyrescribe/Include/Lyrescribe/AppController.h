//
// Created by Javier Sauceda on 2/11/26.
//
#pragma once
#include "AppSettings.h"
#include "AudioEngine.h"
#include "CustomLookAndFeel.h"

//defining our start playback mode
enum class StartPlaybackMode {
	fromMarker,
	fromCurrentPosition,
	fromBeginning,
};

/**
 * This class handles all interactions/requests between the UI and the data structures and audio engine
 */
class AppController : public juce::ChangeListener,
public juce::Timer,
public juce::ChangeBroadcaster
{
public:
	AppController(AppSettings& state, AudioEngine& engine, juce::ApplicationCommandManager& commandManager) :
		appSettings(state), audioEngine(engine), themeSettings(appSettings.getThemeSettings()), appCommandManager(commandManager)  {
		audioEngine.addChangeListener(this);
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
	static double parseTimeString(const juce::String& input);

	//void waveformClicked    (double position);
	void loadFile();
	bool keyPressHandler(const juce::KeyPress& k);
	bool keyStateChanged(bool isKeyDown);
	void pausePlayback() const;
	void stopPlayback() const;
	void startPlayback() const;
	void spaceBarPressed() const;


	void resetPlaybackPosition() const;
	void togglePlayback() const;
	void setPlayheadMode(PlayheadMode mode);

	PlayheadMode getPlayheadMode()			const { return playheadMode; }
	PlaybackState getPlaybackState()		const { return audioEngine.getPlaybackState(); }

	//returns the playback position in seconds
	double getPlaybackPosition()			const { return audioEngine.getPlaybackPositionSeconds(); }
	double getLastPlaybackPosition()		const { return lastClickedPlaybackPosition; }
	double getLoadedFileLengthSeconds()		const { return appSettings.getLoadedFileLengthSeconds();}
	double getVisualPlaybackPosition()		const { return visualPlaybackPosition; }
	bool   getLoadedFileFlag()				const { return appSettings.getFileLoadedFlag();}
	bool   getLoopingFlag()					const { return isLooping; }
	double getLoopStartPosition()			const { return loopStartPosition;}
	double getLoopEndPosition()				const { return loopEndPosition;}

	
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

	void setDarkTheme()
	{
		auto& t = themeSettings;

		t.setName("Dark");
//		//appSettings.customLookAndFeelIn.setColour(juce::TextButton::buttonColourId, themeSettings.getBackground());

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
		//appSettings.customLookAndFeelIn.setColour(juce::TextButton::buttonColourId, themeSettings.getBackground());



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
	//Keeping track of the internal restart request. May not need the AppState one.
	void updateScrubState();
	bool restartRequested				= false;
	bool wasPlaying						= false;
	bool keyboardScrubbing				= false;
	bool fastForwardKeyDown				= false;
	bool rewindKeyDown					= false;
	bool isLooping						= false;
	bool insideLoopRegion				= false;
	bool smoothLooping					= true;
	int lastPressedDirection			= 0; // -1 = rewind, +1 = forward
	int  scrubDirection					= 0;

	double visualPlaybackPosition		=  0.0;
	double lastClickedPlaybackPosition	= -1.0;
	double loopStartPosition			= 5.0;
	double loopEndPosition				= 10.0;

	//defaulting to "from current position"
	StartPlaybackMode startPlaybackMode{StartPlaybackMode::fromCurrentPosition};



	AppSettings& appSettings;
	AudioEngine& audioEngine;
	ThemeSettings themeSettings;
	juce::ApplicationCommandManager& appCommandManager;
	

	//Keyboard bindings
	int togglePlaybackKey = juce::KeyPress::spaceKey;
	int customFastForwardKey = juce::KeyPress::rightKey;
	int customRewindKey = juce::KeyPress::leftKey;

	//File chooser
	std::unique_ptr<juce::FileChooser> chooser;


};