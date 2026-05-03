#pragma once
#include <juce_core/juce_core.h>
//#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
//#include <juce_gui_extra/juce_gui_extra.h>

#include "AppController.h"
#include "AppSettings.h"
#include "AudioEngine.h"
//#include "WaveformDisplay.h"
#include "LyrescribeBinaryData.h"
#include "Haptics.h"
#include "GLOBAL_CONSTANTS.h"

enum radioButtonIDs {
	startPlaybackModeRadioButtons = 1001,
};

//does this need a timer?
class PlaybackControls :
	public juce::Component,
	public juce::ChangeListener,
	public juce::Slider::Listener,
	public juce::Timer {

public:
	PlaybackControls(AppSettings& state, AppController& controller) :
		appState(state), appController(controller) {

		//Should be enough for the controls
		startTimerHz(20);
		setWantsKeyboardFocus(false);

		//Listening to audio state so we can update
		appState.addChangeListener(this);
		appController.addChangeListener(this);

		//adding out buttons to the Component
		using namespace Lyrescribe::BinaryData; {
			playBtnIcon = juce::Drawable::createFromImageData(playButton_svg, playButton_svgSize);
			playBtnIconHover = juce::Drawable::createFromImageData(playButtonLight_svg, playButtonLight_svgSize);
			playBtnIconDown = juce::Drawable::createFromImageData(playButtonDark_svg, playButtonDark_svgSize);

			pauseBtnIcon = juce::Drawable::createFromImageData(pauseButton_svg, pauseButton_svgSize);
			pauseBtnIconHover = juce::Drawable::createFromImageData(pauseButtonLight_svg, pauseButtonLight_svgSize);
			pauseBtnIconDown = juce::Drawable::createFromImageData(pauseButtonDark_svg, pauseButtonDark_svgSize);

			stopBtnIcon = juce::Drawable::createFromImageData(stopButton_svg, stopButton_svgSize);
			stopBtnIconHover = juce::Drawable::createFromImageData(stopButtonLight_svg, stopButtonLight_svgSize);
			stopBtnIconDown = juce::Drawable::createFromImageData(stopButtonDark_svg, stopButtonDark_svgSize);

			//loopBtnIcon = juce::Drawable::createFromImageData(loopButton_svg, loopButton_svgSize);
			//loopBtnIconHover = juce::Drawable::createFromImageData(loopButton_svg, loopButton_svgSize);
			//loopBtnIconDown = juce::Drawable::createFromImageData(loopButton_svg, loopButton_svgSize);

			speakerLoud = juce::Drawable::createFromImageData(speakerOn_svg,speakerOn_svgSize);
		};

		//Setting our buttons images=================================
		playButton.setImages(
			playBtnIcon.get(),        // normal
			playBtnIconHover.get(),   // hover
			playBtnIconDown.get(),    // down
			nullptr,               // disabled
			nullptr
		);

		pauseButton.setImages(
			pauseBtnIcon.get(),        // normal
			pauseBtnIconHover.get(),   // hover
			pauseBtnIconDown.get(),    // down
			nullptr,               // disabled
			nullptr
		);

		stopButton.setImages(
			stopBtnIcon.get(),        // normal
			stopBtnIconHover.get(),   // hover
			stopBtnIconDown.get(),    // down
			nullptr,               // disabled
			nullptr
		);

		/*

		loopButton.setImages(
			loopBtnIcon.get(),
			loopBtnIconHover.get(),
			loopBtnIconDown.get()
			);
			*/
		loopButton.setClickingTogglesState(true);
		loopButton.setColour(juce::TextButton::buttonOnColourId,  juce::Colours::lightgreen);
		loopButton.setColour(juce::TextButton::textColourOnId,    juce::Colours::black);
		loopButton.setColour(juce::TextButton::textColourOffId,   juce::Colours::white);
		loopButton.onClick = [this] { appController.toggleLoopingFlag(); };

		//Adding and making visible ==========================
		addAndMakeVisible(&playButton);
		addAndMakeVisible(&stopButton);
		addAndMakeVisible(&pauseButton);
		addAndMakeVisible(&loopButton);
		addAndMakeVisible(&volumeSlider);
		addAndMakeVisible(&volumeLabel);
		addAndMakeVisible(&playbackLocationIndicator);
		

		addAndMakeVisible(&playMode_fromBeginning);
		addAndMakeVisible(&playMode_fromCurrentPos);
		addAndMakeVisible(&playMode_fromMarker);

		playMode_fromBeginning.setRadioGroupId(radioButtonIDs::startPlaybackModeRadioButtons);
		playMode_fromCurrentPos  .setRadioGroupId(radioButtonIDs::startPlaybackModeRadioButtons);
		//setting our default to be this setting
		playMode_fromCurrentPos  .setToggleState(true, juce::sendNotification);
		playMode_fromMarker     .setRadioGroupId(radioButtonIDs::startPlaybackModeRadioButtons);

		//Assigning lambdas===================================
		/*Binding our button to the function upon click
		accessible now that we've added the reference in add and make visible
		Creating lambda function object. Will assign to data member onClick, meaning it can change dynamically
		onClick belongs to the button and will be overwritten with the lambda.
		Only one callback can exist at a time.
		[this] is a lambda capture list, it defines what the function can access.
		We make playBtnClicked function to be what happens when
		whoever "this" points to executes onClick.
		"this" being our button in this case
		 */
		playButton.onClick = [this] {appController.playBtnPressed(); };
		//playButton.onStateChange = {[this] {Haptics::tick();}};
		stopButton.onClick = [this] {appController.stopBtnPressed(); };
		pauseButton.onClick = [this] {appController.pauseBtnPressed(); };
		loopButton.onStateChange = [this] {appController.setLoopingFlag(loopButton.getToggleState()); };
		playbackLocationIndicator.onTextChange = [this] {updatePlaybackLabel(playbackLocationIndicator.getText());};
		playMode_fromBeginning.onClick	= [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromBeginning);};
		playMode_fromCurrentPos.onClick = [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromCurrentPosition);};
		playMode_fromMarker.onClick     = [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromMarker);};

		//TODO evaluate whether this is useful to handle outside of here or just use the callback.
		//volumeSlider.onValueChange = [this] {(appController.volumeSliderChanged(volumeSlider.getValue()));};

		//Setting enable state===============================
		playButton.setEnabled(false);
		stopButton.setEnabled(false);
		pauseButton.setEnabled(false);
		loopButton.setEnabled(false);
		volumeSlider.setEnabled(false);
		playbackLocationIndicator.setEnabled(false);

		//Slider
		volumeSlider.addListener(this);
		volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
		volumeSlider.setRange(0, 200, 0.1);
		//volumeSlider.setSkewFactorFromMidPoint(50);
		//volumeSlider.setSkewFactor(1,true);
		volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 32);

		volumeSlider.setValue(100);
		volumeSlider.setNumDecimalPlacesToDisplay(2);
		//volumeLabel.setText("Volume",juce::dontSendNotification);
		volumeLabel.setEditable(true);
		volumeLabel.onTextChange = [this] {appController.volumeSliderChanged(volumeLabel.getText().getDoubleValue()); };
		//volumeLabel.attachToComponent(&volumeSlider,false);
		//volumeLabel.setBounds(volumeLabel.getBounds().withTrimmedBottom(10));

		//Playback position label - disabled for now
		playbackLocationIndicator.setEditable(false, false, true);
	}

	~PlaybackControls() override {
		// Important: remove listener in destructor!
		appState.removeChangeListener(this);
		appController.removeChangeListener(this);
		volumeSlider.removeListener(this);
	}

	//updating based on the state that we will receive from AudioEngine
	void updateFromState(PlaybackState currentPlaybackState);
	void updatePlaybackLabelStyle();
	void updatePlaybackLabel(const juce::String& newText);

	//=================Button Functions=====================================
	void sliderValueChanged(juce::Slider* slider) override;
	bool keyPressed(const juce::KeyPress& k) override;

	//Timer callback=========================================================
	void timerCallback() override;
	//Key change ============================================================
   // bool keyStateChanged(bool isKeyDown) override;

	//Member variables getters ==============================================
	//TODO use this somewhere else and move them outside of here
	int getFastForwardKey() const { return customFastForwardKey; }
	int getRewindKey() const { return customRewindKey; }

private:

	//initializing our Buttons
	//juce::DrawableButton playPauseButton;
	juce::DrawableButton stopButton{ "Stop Button",  juce::DrawableButton::ImageFitted };
	std::unique_ptr<juce::Drawable> stopBtnIcon;
	std::unique_ptr<juce::Drawable> stopBtnIconHover;
	std::unique_ptr<juce::Drawable> stopBtnIconDown;

	juce::DrawableButton playButton{ "Play Button",  juce::DrawableButton::ImageFitted };
	std::unique_ptr<juce::Drawable> playBtnIcon;
	std::unique_ptr<juce::Drawable> playBtnIconHover;
	std::unique_ptr<juce::Drawable> playBtnIconDown;

	juce::DrawableButton pauseButton{ "Pause Button", juce::DrawableButton::ImageFitted };
	std::unique_ptr<juce::Drawable> pauseBtnIcon;
	std::unique_ptr<juce::Drawable> pauseBtnIconHover;
	std::unique_ptr<juce::Drawable> pauseBtnIconDown;

	/*
	juce::DrawableButton loopButton{"Loop Button", juce::DrawableButton::ImageFitted };
	std::unique_ptr<juce::Drawable> loopBtnIcon;
	std::unique_ptr<juce::Drawable> loopBtnIconHover;
	std::unique_ptr<juce::Drawable> loopBtnIconDown;
	*/
	juce::TextButton loopButton {"Loop" };

	juce::Label startPlaybackModeLabel {{}, "Position to start playback from: "};
	juce::ToggleButton	playMode_fromCurrentPos	{"Current"},
						playMode_fromMarker		{"Marker"},
						playMode_fromBeginning	{"Beginning"};

	std::unique_ptr<juce::Drawable> speakerLoud;
	std::unique_ptr<juce::Drawable> speakerQuiet;

	juce::Rectangle<int> playbackButtons;
	juce::Rectangle<int> volumeIcon;
	juce::Label playbackLocationIndicator;
	juce::Slider volumeSlider;
	juce::Label volumeLabel;
	//double volumeCurrentValue = 0.0f;

	//Scrubbing Variables =======================================================
	double volumeLastValue = 0.0f;
	//double scrubDuration = 0.330;//in seconds
	int scrubDirection = 0; //1 for forward, -1 for backwards

	//==================Keyboard Control Mappings================================
	int customRewindKey = juce::KeyPress::leftKey;
	int customFastForwardKey = juce::KeyPress::rightKey;
	int togglePlaybackKey = juce::KeyPress::spaceKey;

	void changeListenerCallback(juce::ChangeBroadcaster*) override;

	//must override these
	void paint(juce::Graphics&) override;
	void resized() override;

	//our appSettings
	AppSettings& appState;
	AppController& appController;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackControls)
};

