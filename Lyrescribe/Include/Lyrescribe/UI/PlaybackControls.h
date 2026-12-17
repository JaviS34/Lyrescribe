#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "Playback/AppController.h"
#include "State/AppState.h"
#include "Audio/AudioEngine.h"
#include "LyrescribeBinaryData.h"
#include "Platform/Haptics.h"
#include "GLOBAL_CONSTANTS.h"

/**
 * Playback speed in percent (25..200). 100% sits in the middle of the travel, drags snap to the
 * common practice speeds, and double-click returns to 100%.
 */
class SpeedSlider : public juce::Slider {
public:
	SpeedSlider() {
		setSliderStyle(juce::Slider::LinearHorizontal);
		setRange(25.0, 200.0, 1.0);
		setSkewFactorFromMidPoint(100.0);
		setDoubleClickReturnValue(true, 100.0);
		setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 22);
		setTextValueSuffix(" %");
		setValue(100.0, juce::dontSendNotification);
		setTooltip("Playback speed (pitch is kept). Double-click for 100%");
	}

	double snapValue(double attemptedValue, DragMode dragMode) override {
		if (dragMode == notDragging)
			return attemptedValue; // typed values are taken as-is
		for (const double detent : { 50.0, 75.0, 100.0, 125.0, 150.0 })
			if (std::abs(attemptedValue - detent) <= 2.5)
				return detent;
		return attemptedValue;
	}
};

/** Small toggle with a drawn keyboard icon (theme-coloured, so no SVG asset). Lit when the piano shows. */
class PianoToggleButton : public juce::Button {
public:
	explicit PianoToggleButton(ThemeSettings& themeIn) : juce::Button("Piano"), theme(themeIn) {
		setClickingTogglesState(false); // mirrors the app setting instead
		setTooltip("Show / hide the piano keyboard (Cmd+K)");
		setMouseCursor(juce::MouseCursor::PointingHandCursor);
	}

	void paintButton(juce::Graphics& g, bool highlighted, bool down) override {
		const bool on = getToggleState();
		auto box = getLocalBounds().toFloat().reduced(1.0f);
		const auto accent = theme.getAccent();
		g.setColour(on ? accent.withAlpha(down ? 0.55f : 0.35f)
		               : theme.getText().withAlpha(down ? 0.18f : (highlighted ? 0.12f : 0.06f)));
		g.fillRoundedRectangle(box, 6.0f);
		g.setColour(on ? accent : theme.getText().withAlpha(0.2f));
		g.drawRoundedRectangle(box, 6.0f, 1.0f);

		// Icon: four white keys with three black keys.
		auto icon = box.withSizeKeepingCentre(juce::jmin(26.0f, box.getWidth() - 10.0f), juce::jmin(16.0f, box.getHeight() - 10.0f));
		const auto ink = on ? juce::Colours::white : theme.getText().withAlpha(isEnabled() ? 0.8f : 0.35f);
		const float w = icon.getWidth() / 4.0f;
		g.setColour(ink);
		g.drawRoundedRectangle(icon, 2.0f, 1.2f);
		for (int i = 1; i < 4; ++i)
			g.fillRect(icon.getX() + i * w - 0.5f, icon.getY() + icon.getHeight() * 0.55f, 1.0f, icon.getHeight() * 0.45f);
		for (int i : { 1, 2, 3 })
			g.fillRoundedRectangle(icon.getX() + i * w - w * 0.3f, icon.getY(), w * 0.6f, icon.getHeight() * 0.6f, 1.0f);
	}

private:
	ThemeSettings& theme;
};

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
	PlaybackControls(AppState& state, AppController& controller) :
		appState(state), appController(controller), themeSettings(state.getThemeSettings()) {

		//Should be enough for the controls
		startTimerHz(20);
		setWantsKeyboardFocus(false);

		//Listening to audio state so we can update
		appState.addChangeListener(this);
		appController.addChangeListener(this);
		themeSettings.onChange = [this] { repaint(); };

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

		loopButton.setClickingTogglesState(true);
		loopButton.setColour(juce::TextButton::buttonOnColourId,  juce::Colours::lightgreen);
		loopButton.setColour(juce::TextButton::textColourOnId,    juce::Colours::black);
		loopButton.setColour(juce::TextButton::textColourOffId,   juce::Colours::white);
		loopButton.onClick = [this] { appController.setLoopingFlag(loopButton.getToggleState()); };

		//Adding and making visible ==========================
		addAndMakeVisible(&playButton);
		addAndMakeVisible(&stopButton);
		addAndMakeVisible(&pauseButton);
		addAndMakeVisible(&loopButton);
		addAndMakeVisible(&pianoButton);
		pianoButton.onClick = [this] { if (onPianoToggled) onPianoToggled(); };
		addAndMakeVisible(&volumeSlider);
		addAndMakeVisible(&speedSlider);
		addAndMakeVisible(&volumeCaption);
		addAndMakeVisible(&speedCaption);
		for (auto* caption : { &volumeCaption, &speedCaption }) {
			caption->setJustificationType(juce::Justification::centredRight);
			caption->setFont(juce::FontOptions(13.0f));
		}
		speedSlider.setValue(appController.getPlaybackSpeed() * 100.0, juce::dontSendNotification);
		speedLastValue = speedSlider.getValue();
		speedSlider.addListener(this);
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
		playButton.onClick = [this] {appController.playBtnPressed(); };
		stopButton.onClick = [this] {appController.stopBtnPressed(); };
		pauseButton.onClick = [this] {appController.pauseBtnPressed(); };
		playbackLocationIndicator.onTextChange = [this] {updatePlaybackLabel(playbackLocationIndicator.getText());};
		playMode_fromBeginning.onClick	= [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromBeginning);};
		playMode_fromCurrentPos.onClick = [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromCurrentPosition);};
		playMode_fromMarker.onClick     = [this] {appController.setStartPlaybackMode(StartPlaybackMode::fromMarker);};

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
		volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 22);

		volumeSlider.setValue(100);
		volumeSlider.setNumDecimalPlacesToDisplay(2);

		//Playback position label - disabled for now
		playbackLocationIndicator.setEditable(false, false, true);
	}

	~PlaybackControls() override {
		// Important: remove listener in destructor!
		appState.removeChangeListener(this);
		appController.removeChangeListener(this);
		volumeSlider.removeListener(this);
		speedSlider.removeListener(this);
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

	/** Called when the piano toggle is clicked (MainComponent flips the setting via AppController). */
	std::function<void()> onPianoToggled;

	//Member variables getters ==============================================
	//TODO use this somewhere else and move them outside of here
	int getFastForwardKey() const { return customFastForwardKey; }
	int getRewindKey() const { return customRewindKey; }

private:

	AppState& appState;
	AppController& appController;
	ThemeSettings themeSettings; // declared before the buttons that draw with it

	//initializing our Buttons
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

	juce::TextButton loopButton {"Loop" };
	PianoToggleButton pianoButton { themeSettings };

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
	juce::Label volumeCaption { {}, "Volume" }, speedCaption { {}, "Speed" };
	SpeedSlider speedSlider;
	double speedLastValue = 100.0;

	//Scrubbing Variables =======================================================
	double volumeLastValue = 0.0f;
	int scrubDirection = 0; //1 for forward, -1 for backwards

	//==================Keyboard Control Mappings================================
	int customRewindKey = juce::KeyPress::leftKey;
	int customFastForwardKey = juce::KeyPress::rightKey;
	int togglePlaybackKey = juce::KeyPress::spaceKey;

	void changeListenerCallback(juce::ChangeBroadcaster*) override;

	//must override these
	void paint(juce::Graphics&) override;
	void resized() override;


	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaybackControls)
};
