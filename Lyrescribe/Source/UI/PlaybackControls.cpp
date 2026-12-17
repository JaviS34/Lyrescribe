#include "UI/PlaybackControls.h"
#include "Util/TimeFormat.h"


void PlaybackControls::updateFromState(PlaybackState currentPlaybackState) {
	//Only evaluate if we've loaded a file
	if (appState.getFileLoadedFlag()) {

		volumeSlider.setEnabled(true);
		playbackLocationIndicator.setEnabled(true);
		loopButton.setEnabled(true);

		if (currentPlaybackState == PlaybackState::Playing) {
			playButton.setEnabled(true);
			stopButton.setEnabled(true);
			pauseButton.setEnabled(true);
			return;
		}
		if (currentPlaybackState == PlaybackState::Paused) {
			playButton.setEnabled(true);
			stopButton.setEnabled(true);
			pauseButton.setEnabled(false);
			return;
		}
		if (currentPlaybackState == PlaybackState::Stopped || currentPlaybackState == PlaybackState::Stopping) {
			playButton.setEnabled(true);
			stopButton.setEnabled(true);
			pauseButton.setEnabled(false);
			return;
		}
	}
	else {
		playButton.setEnabled(false);
		stopButton.setEnabled(false);
		pauseButton.setEnabled(false);
		volumeSlider.setEnabled(false);
		loopButton.setEnabled(false);
		playbackLocationIndicator.setEnabled(false);
		return;
	}

}

//=================Button Functions=====================================



void PlaybackControls::sliderValueChanged(juce::Slider* slider) {
	if (slider == &volumeSlider) {
		if (int(volumeSlider.getValue()) % 25 == 0 && int(volumeLastValue) != int(volumeSlider.getValue())) {
			Haptics::tick();
		}
		appController.volumeSliderChanged(volumeSlider.getValue());
		volumeLastValue = volumeSlider.getValue();
	}

}

void PlaybackControls::paint(juce::Graphics& g) {
	float const cornerRoundness = LyreGlobals::CORNER_ROUNDNESS;

	g.setColour(themeSettings.getPlaybackBackground());
	juce::Path clipPath;
	clipPath.addRoundedRectangle(getLocalBounds(), cornerRoundness);
	g.saveState();
	g.reduceClipRegion(clipPath);
	g.fillAll();
	g.restoreState();

	// Limiter activity: a small dot by the volume slider that glows while the output is being held
	// below 0 dBFS (more reduction = brighter). Hover the slider for the exact amount.
	const float reduction = appController.getLimiterReductionDb();
	if (appController.getLimiterEnabled() && reduction > 0.3f) {
		const auto dot = juce::Rectangle<float>(7.0f, 7.0f).withCentre({ volumeSlider.getRight() - 4.0f, volumeSlider.getY() - 2.0f });
		const float intensity = juce::jlimit(0.3f, 1.0f, reduction / 6.0f);
		g.setColour(juce::Colour(0xffffb020).withAlpha(intensity * 0.35f));
		g.fillEllipse(dot.expanded(3.0f));
		g.setColour(juce::Colour(0xffffb020).withAlpha(intensity));
		g.fillEllipse(dot);
	}

	if (speakerLoud!= nullptr) {
		speakerLoud->drawWithin(g,
				volumeIcon.toFloat().reduced(5),
				juce::RectanglePlacement::centred,
				1.0f); // opacity
	}

}
void PlaybackControls::resized()
{
    auto bounds = getLocalBounds();

    // --- LEFT: Volume ---
    auto leftArea = bounds.removeFromLeft(bounds.getWidth() / 3);

    auto volumeIconArea = leftArea.removeFromRight(30);
    volumeIcon = volumeIconArea;

    volumeSlider.setBounds(leftArea.reduced(10, 20));
    volumeLabel.attachToComponent(&volumeSlider, false);

    // --- LEFT-MID: Play modes ---
    bounds.removeFromLeft(10);
    auto playModeArea = bounds.removeFromLeft(120);
    int modeHeight = playModeArea.getHeight() / 3;

    playMode_fromBeginning.setBounds(playModeArea.removeFromTop(modeHeight));
    playMode_fromCurrentPos.setBounds(playModeArea.removeFromTop(modeHeight));
    playMode_fromMarker.setBounds(playModeArea.removeFromTop(modeHeight));

    startPlaybackModeLabel.attachToComponent(&playMode_fromBeginning, false);

    // --- RIGHT: Indicator (anchored to the far right) ---
    const int indicatorWidth  = 120;
    const int indicatorHeight = 30;

    auto indicatorArea = bounds.removeFromRight(indicatorWidth);
    playbackLocationIndicator.setBounds(
        indicatorArea.withSizeKeepingCentre(indicatorWidth, indicatorHeight)
    );

    // --- RIGHT-MID: Loop button (between transport and indicator) ---
    const int loopWidth  = 70;
    const int loopHeight = 28;

    auto loopArea = bounds.removeFromRight(loopWidth + 20); // +20 for padding
    loopButton.setBounds(loopArea.withSizeKeepingCentre(loopWidth, loopHeight));

    // --- Piano toggle, just left of the loop button ---
    auto pianoArea = bounds.removeFromRight(44 + 6);
    pianoButton.setBounds(pianoArea.withSizeKeepingCentre(44, 28).translated(3, 0));

    // --- CENTER: Transport (centered in remaining space) ---
    const int spacing = 10;
    const int height  = bounds.getHeight();

    int playSize = juce::jmin(height, 55);
    int sideSize = static_cast<int>(playSize * 0.85f);

    int transportWidth = playSize + (sideSize * 2) + (spacing * 2);

    auto transportArea = bounds.withSizeKeepingCentre(transportWidth, playSize);

    auto stopArea  = transportArea.removeFromLeft(sideSize);
    transportArea.removeFromLeft(spacing);

    auto playArea  = transportArea.removeFromLeft(playSize);
    transportArea.removeFromLeft(spacing);

    auto pauseArea = transportArea.removeFromLeft(sideSize);

    stopButton.setBounds(stopArea);
    playButton.setBounds(playArea);
    pauseButton.setBounds(pauseArea);
}

//TODO check if this is worth keeping here or just getting rid of it completely.
bool PlaybackControls::keyPressed(const juce::KeyPress& k) {
	return false;
}

//Listener Callbacks=======================================================================
//TODO - use value tree to update: better way.
void PlaybackControls::changeListenerCallback(juce::ChangeBroadcaster* source) {
	if (source == &appController) {
		//updateFromState(appController.getPlaybackState());
	}
}

//Timer Callbacks=======================================================================
void PlaybackControls::timerCallback() {
	//JUCES code to format our display( ONLY DISPLAY)
	//TODO make this reactive and not polling
	// Looping can change from elsewhere (e.g. creating a loop on the ruler), so mirror it both ways.
	if (loopButton.getToggleState() != appController.getLoopingFlag()) {
		loopButton.setToggleState(appController.getLoopingFlag(), juce::dontSendNotification);
	}
	updateFromState(appController.getPlaybackState());
	volumeSlider.setTooltip(appController.getLimiterEnabled()
	                            ? "Volume. The output limiter keeps it from clipping (amber dot = limiting)"
	                            : "Volume (limiter off - loud settings can clip)");
	if (pianoButton.getToggleState() != appController.getPianoVisible())
		pianoButton.setToggleState(appController.getPianoVisible(), juce::dontSendNotification);
	if (!playbackLocationIndicator.isBeingEdited()) {
		if (appState.getFileLoadedFlag()) {
			//only edit or update if not currently being edited
			auto positionString = TimeFormat::formatSecondsAsTimecode(appController.getVisualPlaybackPosition());
			playbackLocationIndicator.setText(positionString, juce::dontSendNotification);
		}
		else {
			playbackLocationIndicator.setColour(juce::Label::textColourId, juce::Colours::white);
			playbackLocationIndicator.setText("", juce::dontSendNotification);

		}
		updatePlaybackLabelStyle();
	}

	repaint();
}

void PlaybackControls::updatePlaybackLabel(const juce::String& newText)
{
	if (playbackLocationIndicator.isBeingEdited())
		return;

	if (playbackLocationIndicator.getText() != newText) {
		playbackLocationIndicator.setText(newText, juce::dontSendNotification);
		appController.timeLabelEdited(newText);
	}
}

void PlaybackControls::updatePlaybackLabelStyle()
{
	if (playbackLocationIndicator.isBeingEdited())
		return;

	const juce::FontOptions fontOptionsEditing{ LyreGlobals::TIME_LABEL_SIZE + 3 };
	const juce::FontOptions fontOptionsNormal{ LyreGlobals::TIME_LABEL_SIZE };

	if (appController.getPlayheadMode() == PlayheadMode::Scrubbing)
	{
		playbackLocationIndicator.setFont(fontOptionsEditing);
		playbackLocationIndicator.setColour(juce::Label::textColourId, juce::Colours::lightgreen);
	}
	else
	{
		playbackLocationIndicator.setFont(fontOptionsNormal);
		playbackLocationIndicator.setColour(juce::Label::textColourId, juce::Colours::white);
	}
}
