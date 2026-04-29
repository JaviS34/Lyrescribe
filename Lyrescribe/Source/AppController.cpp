//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

#include <chrono>

#include "GLOBAL_CONSTANTS.h"

void AppController::setPlayheadMode(PlayheadMode mode) {
	previousMode = playheadMode;
	playheadMode = mode;
	switch(mode){
		case PlayheadMode::FollowingTransport:
			DBG("Playhead Mode: Following Transport");
			break;
		case PlayheadMode::Scrubbing:
			DBG("Playhead Mode: Scrubbing");
			break;
		case PlayheadMode::AnimatingSeek:
			DBG("Playhead Mode: Animating Seek");
			break;
		default:
			break;
	}
	//at the moment we should not be ever writing this, probably need to remove
	jassert(mode != PlayheadMode::AnimatingSeek);
	//This should be the only place we write to state directly on the playhead mode!!

	//This means user finished scrubbing, sync position ONCE
	if (previousMode == PlayheadMode::Scrubbing && mode == PlayheadMode::FollowingTransport) {
		double const timeToSyncTo = visualPlaybackPosition;
		DBG("Updating syncing to: " << timeToSyncTo);
		//TODO this caused me major race conditions issues with the timer. Probably needs a better implementation.
		requestPlaybackPosition(timeToSyncTo);
		visualPlaybackPosition = (timeToSyncTo);
	}

}

void AppController::timerCallback() {

	const double enginePos = audioEngine.getPlaybackPositionSeconds();

	//visualPlaybackPosition = (enginePos);   

	//If no longer scrubbing: (should imply current mode is NOT scrubbing
	if (playheadMode == PlayheadMode::FollowingTransport) {
		visualPlaybackPosition = (enginePos);   //Visual Position In State
	}

	else if (playheadMode == PlayheadMode::Scrubbing) {
		if (keyboardScrubbing) {
			//IDEA should try not changing the position if we detect a toggle in direction, that small little bit
			double newPos = visualPlaybackPosition + (LyreGlobals::SCRUB_DISCRETE_DURATION * scrubDirection);
			//Constraining to a region
			newPos = juce::jlimit<double> (0.0f, appSettings.getLoadedFileLengthSeconds(), newPos);
			visualPlaybackPosition = (newPos);
			return;
		}
	}
}

void AppController::changeListenerCallback(juce::ChangeBroadcaster* broadcaster) {
	if (broadcaster == &audioEngine) {
		
		sendChangeMessage();
	}
}

void AppController::requestPlaybackPosition(double position) const {
	audioEngine.setPlaybackPositionSeconds(position);
}

//If audio is playing, pause playback. Otherwise, do nothing
void AppController::pausePlayback() {
	
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		audioEngine.requestStop();
	}
}

/**
 * Sets playback position to 0.
 */
void AppController::resetPlaybackPosition() {
	audioEngine.setPlaybackPositionSeconds(0.0);

}
/**
 * @brief Stops audio playback and sets position to 0.
 */
void AppController::stopPlayback() {
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		//Only stop if playback is actually happening
		audioEngine.requestStop();
	}

	//Reset position on all cases
	audioEngine.setPlaybackPositionSeconds(0.0);
}

/**
 * If possible to do so, it will request the audio engine to start playback.
 */
void AppController::startPlayback()
{
	//TODO what if it times out or there's an error?
	if (!audioEngine.isPlaying())
	{
		audioEngine.requestStart();
	}
}

void AppController::togglePlayback() {
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		pausePlayback();
	}
	else {
		startPlayback();
	}
}

void AppController::playBtnPressed() {
	auto playState = audioEngine.getPlaybackState();
	auto playPos = audioEngine.getPlaybackPositionSeconds();

	switch (startPlaybackMode) {
		case StartPlaybackMode::fromCurrentPosition:
			//stopped or paused
			if (playState == PlaybackState::Stopped || playState == PlaybackState::Paused) {
				startPlayback();
				return;
			}
			//playing
			if (playState == PlaybackState::Playing) {
				//todo determine what to do in this case
				//resetPlaybackPosition();
				return;
			}
			break;
		case StartPlaybackMode::fromBeginning:
			resetPlaybackPosition();
			startPlayback();
			return;
			break;
		case StartPlaybackMode::fromMarker:
			requestPlaybackPosition(lastClickedPlaybackPosition);
			if (playState == PlaybackState::Stopped || playState == PlaybackState::Paused) {
				startPlayback();
				return;
			}
			//playing, just return since we already set the position.
			if (playState == PlaybackState::Playing) {
				return;
			}
}




	//If playing and further than last playback position, restart from there
	if (playState == PlaybackState::Playing && (lastClickedPlaybackPosition < audioEngine.getPlaybackPositionSeconds())) {
		audioEngine.setPlaybackPositionSeconds(lastClickedPlaybackPosition);
		return;
	}
	//if playing, and before our playback position just play, this case should never be entered
	if (playState == PlaybackState::Playing) {
		resetPlaybackPosition();
		std::cout << "Possible bug, entered case that should not be posible";
		return;
	}
}


void AppController::stopBtnPressed() {
	//If playing, first pause playback
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		pausePlayback();
	}
	//If audio is not playing, stop the playback (reset playback to 0)
	else {
		stopPlayback();
	}
}
void AppController::pauseBtnPressed() {
	//If audio is playing, pause playback. Otherwise, do nothing
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		pausePlayback();
		return;
	}
}
void AppController::volumeSliderChanged(const double newValue) const {
	const auto gainToRequest = static_cast<float>(newValue / 100);
	audioEngine.setVolume(gainToRequest);
}

void AppController::timeLabelEdited(const juce::String& newTime) {

	if (newTime.length() > 20) return;

	const juce::String parseChars = "./|: ";

	double newMillis = 0;
	double newSeconds = 0;
	double newMinutes = 0;
	double newHours = 0;

	if (newTime.containsAnyOf(parseChars)) {
		int numSpecialChars = 0;
		int nextParseCharIndex = 0;

		for (int i = 0; i < newTime.length(); i++) {
			for (int j = 0; j < parseChars.length(); j++) {
				if (newTime[i] == parseChars[j]) {
					switch (i) {
						// case 0: newHours    = newTime.substring(nextParseCharIndex,i).getDoubleValue(); break;
						case 0: newMinutes = newTime.substring(nextParseCharIndex, i).getDoubleValue(); break;
						case 1: newSeconds = newTime.substring(nextParseCharIndex, i).getDoubleValue(); break;
						case 2: newMillis = newTime.substring(nextParseCharIndex, i).getDoubleValue(); break;
						default: break;
					}
					numSpecialChars++;
					nextParseCharIndex++;
					if (numSpecialChars > 4) return;
				}
			}
		}
	}
	const double newTimeSeconds = newHours * 3600 + newMinutes * 60 + newSeconds + newMillis / 1000;
	requestPlaybackPosition(newTimeSeconds);


}

void AppController::loadFile() {

	chooser = std::make_unique<juce::FileChooser>("Select a Wave file to play...",
		juce::File{},
		"*.wav,*.mp3");                     // [7]
	auto chooserFlags = juce::FileBrowserComponent::openMode
		| juce::FileBrowserComponent::canSelectFiles;

	chooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc) {
		auto file = fc.getResult();
		//if valid file
		if (file != juce::File{}) {
			if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
			stopPlayback();
			}
			if (audioEngine.loadFile(file)) {

				appSettings.setFileLoadedFlag(true);
				appSettings.setLoadedFileName(audioEngine.getFileName());
				appSettings.setLoadedFileLength(audioEngine.getFileLengthInSeconds());

			}
		}
	});
	sendChangeMessage();

}

/**
 *
 * @param k Reference to the key pressed
 * @return Returns true if press was handled/consumed by the function.
 */
bool AppController::keyPressHandler(const juce::KeyPress& k)
{
	if (appSettings.getFileLoadedFlag() == 0)
		return false;

	if (k.getKeyCode() == togglePlaybackKey)
	{
		togglePlayback();
		return true;
	}

	if (k.getKeyCode() == customRewindKey)
	{
		rewindKeyDown = true;
		lastPressedDirection = -1;
	}
	else if (k.getKeyCode() == customFastForwardKey)
	{
		fastForwardKeyDown = true;
		lastPressedDirection = +1;
	}
	else
		return false;

	updateScrubState();
	return true;
}

bool AppController::keyStateChanged(bool isKeyDown)
	{
		rewindKeyDown = juce::KeyPress::isKeyCurrentlyDown(customRewindKey);
		fastForwardKeyDown = juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey);

		updateScrubState();
		return true;
	}


void AppController::updateScrubState()
{
	int newDirection = 0;

	if (rewindKeyDown && fastForwardKeyDown)
	{
		// Both down → last pressed wins
		newDirection = lastPressedDirection;
	}
	else if (rewindKeyDown)
	{
		newDirection = -1;
	}
	else if (fastForwardKeyDown)
	{
		newDirection = +1;
	}

	if (newDirection != 0)
	{
		scrubDirection = newDirection;

		if (playheadMode != PlayheadMode::Scrubbing)
		{
			keyboardScrubbing = true;
			setPlayheadMode(PlayheadMode::Scrubbing);

			wasPlaying = (audioEngine.getPlaybackState() == PlaybackState::Playing);
		}
	}
	else
	{
		// No keys held → exit scrubbing, plus ensure we were keyboard scrubbing, saw a bug loading a file otherwise
		if (playheadMode == PlayheadMode::Scrubbing && keyboardScrubbing)
		{
			keyboardScrubbing = false;
			setPlayheadMode(PlayheadMode::FollowingTransport);
		}
	}
}

//Aux functions
float dBToVolume(float const dB) {
	return powf(10.0f, 0.05f * dB);
}
float VolumeTodB(float const volume) {
	return 20.0f * log10f(volume);
}


