//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

#include "GLOBAL_CONSTANTS.h"

void AppController::setPlayheadMode(PlayheadMode mode) {
	DBG("changing playhead mode");
	previousMode = playheadMode;
	playheadMode = mode;
	//This should be the only place we write to state directly on the playhead mode!!

	//This means user finished scrubbing, sync position ONCE
	if (previousMode == PlayheadMode::Scrubbing && mode == PlayheadMode::FollowingTransport) {
		double const timeToSyncTo = visualPlaybackPosition;
		DBG("updating syncing to: " << timeToSyncTo);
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
			newPos = juce::jlimit<double> (0.0f, appState.getLoadedFileLengthSeconds(), newPos);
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

void AppController::pausePlayback() {
	//If audio is playing, pause playback. Otherwise, do nothing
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
	//if we're stopped or paused, start playback
	if (audioEngine.getPlaybackState() == PlaybackState::Stopped || audioEngine.getPlaybackState() == PlaybackState::Paused) {
		startPlayback();
		return;
	}
	//If playing, we will restart
	if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
		resetPlaybackPosition();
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

				appState.setFileLoadedFlag(true);
				appState.setLoadedFileName(audioEngine.getFileName());
				appState.setLoadedFileLength(audioEngine.getFileLengthInSeconds());

			}
		}
	});

}

/**
 *
 * @param k Reference to the key pressed
 * @return Returns true if press was handled/consumed by the function.
 */
bool AppController::keyPressHandler(const juce::KeyPress& k) {
	//Passing these keys to our playback controls to handle
	if (k.getKeyCode() == togglePlaybackKey
		|| k.getKeyCode() == customFastForwardKey
		|| k.getKeyCode() == customRewindKey) {

		//ignore if no file has been loaded
		if (appState.getFileLoadedFlag() == 0)
			return false;
		if (k.getKeyCode() == togglePlaybackKey) {
			togglePlayback();
			return true;
		}
		if (k.getKeyCode() == customRewindKey || k.getKeyCode() == customFastForwardKey) {
			previousScrubDir = scrubDirection;
			scrubDirection = (k.getKeyCode() == customFastForwardKey ? 1 : -1);
			if (playheadMode != PlayheadMode::Scrubbing) {
				keyboardScrubbing = true;
				setPlayheadMode(PlayheadMode::Scrubbing);

				if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
					wasPlaying = true;
				}
				else {//if not playing
					//this flag may be configurable to change playback behaviour
					wasPlaying = false;
				}
			}
			return true;
		}

	}
	return false;
}

bool AppController::keyStateChanged(bool isKeyDown) {


	if (playheadMode == PlayheadMode::Scrubbing) {

		if (!juce::KeyPress::isKeyCurrentlyDown(customRewindKey) && scrubDirection == -1) {
			setPlayheadMode(PlayheadMode::FollowingTransport);
			keyboardScrubbing = false;
			return true;
		}
		if (!juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey) && scrubDirection == 1) {
			setPlayheadMode(PlayheadMode::FollowingTransport);
			keyboardScrubbing = false;
			return true;
		}
		//consumed the event even though we didn't do anything yet.
		return true;
	}
	//did not consume the event
	return false;
}

//Aux functions
float dBToVolume(float const dB) {
	return powf(10.0f, 0.05f * dB);
}
float VolumeTodB(float const volume) {
	return 20.0f * log10f(volume);
}


