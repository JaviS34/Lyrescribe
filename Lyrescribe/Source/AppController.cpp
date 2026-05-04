//
// Created by Javier Sauceda on 2/11/26.
//


#include "AppController.h"

#include <chrono>

#include "GLOBAL_CONSTANTS.h"

void AppController::setPlayheadMode(PlayheadMode mode) {
    previousMode = playheadMode;
    playheadMode = mode;
    switch (mode) {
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

    switch (playheadMode) {
        //If no longer scrubbing: (should imply current mode is NOT scrubbing
        case PlayheadMode::FollowingTransport:
            visualPlaybackPosition = (enginePos); //Visual Position In State
            //Looping logic
            if (enginePos > loopStartPosition &&
                enginePos < loopEndPosition &&
                !insideLoopRegion && (audioEngine.getPlaybackState() == PlaybackState::Playing)) {
                insideLoopRegion = true;
            }
            if (insideLoopRegion && isLooping && enginePos >= loopEndPosition) {
                if (smoothLooping) {
                    jassert(audioEngine.getPlaybackState() != PlaybackState::Playing);
                    pausePlayback();
                    requestPlaybackPosition(loopStartPosition);
                    startPlayback();
                } else
                    requestPlaybackPosition(loopStartPosition);
            }
            break;

        case PlayheadMode::Scrubbing:
            insideLoopRegion = false;
            if (keyboardScrubbing) {
                //IDEA should try not changing the position if we detect a toggle in direction, that small little bit
                double newPos = visualPlaybackPosition + (LyreGlobals::SCRUB_DISCRETE_DURATION * scrubDirection);
                //Constraining to a region
                newPos = juce::jlimit<double>(0.0f, appSettings.getLoadedFileLengthSeconds(), newPos);
                visualPlaybackPosition = (newPos);
                return;
            }
            break;
        case PlayheadMode::AnimatingSeek:
            break;
    }
}


void AppController::changeListenerCallback(juce::ChangeBroadcaster *broadcaster) {
    if (broadcaster == &audioEngine) {
        sendChangeMessage();
    }
}

/**
 * Requests the audio engine to change playback to a certain position in seconds.
 * @param position The position in seconds to request the audio engine to play, in seconds.
 */
void AppController::requestPlaybackPosition(const double position) const {
    //attempts to smooth the changing of position
    bool isPlaying = false;
    if (audioEngine.isPlaying()) {
        pausePlayback();
        isPlaying = true;
    }
    audioEngine.setPlaybackPositionSeconds(position);

    if (isPlaying) {
        startPlayback();
    }
}

/**
 *If audio is playing, pause playback. Otherwise, do nothing
 */
void AppController::pausePlayback() const {
    if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
        audioEngine.requestStop();
    }
}

/**
 * Sets audio playback position to 0 seconds.
 */
void AppController::resetPlaybackPosition() const {
    audioEngine.setPlaybackPositionSeconds(0.0);
}

/**
 * @brief Stops audio playback and sets position to 0.
 */
void AppController::stopPlayback() const {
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
void AppController::startPlayback() const {
    //TODO what if it times out or there's an error?
    if (!audioEngine.isPlaying()) {
        audioEngine.requestStart();
    }
}

//Function to handle the press of the space bar as a playback button
void AppController::spaceBarPressed() const {
    //if paused
    if (audioEngine.getPlaybackState() == PlaybackState::Paused || audioEngine.getPlaybackState() ==
        PlaybackState::Stopped) {
        playBtnPressed();
    } else {
        pauseBtnPressed();
    }
}

/**
 * @brief Toggles playback.
 */
void AppController::togglePlayback() const {
    if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
        pausePlayback();
    } else {
        startPlayback();
    }
}

/**
 * @brief Handles the press of the play button.
 */
void AppController::playBtnPressed() const {
    auto playState = audioEngine.getPlaybackState();

    //handling different playback modes - set right position
    switch (startPlaybackMode) {
        case StartPlaybackMode::fromCurrentPosition:
            //playing
            if (playState == PlaybackState::Playing) {
                //todo determine what to do in this case, maybe nothing
                return;
            }
            break;
        case StartPlaybackMode::fromBeginning:
            resetPlaybackPosition();
            break;
        case StartPlaybackMode::fromMarker:
            requestPlaybackPosition(lastClickedPlaybackPosition);
            break;
        default:
            break;
    }
    //stopped or paused - start playback
    if (playState == PlaybackState::Stopped || playState == PlaybackState::Paused) {
        startPlayback();
        return;
    }
}

/**
 * @brief Handles the press of the stop button.
 */
void AppController::stopBtnPressed() const {
    auto playState = audioEngine.getPlaybackState();
    //If playing, first pause playback
    if (playState == PlaybackState::Playing) {
        pausePlayback();
        return;
    }
    constexpr float tolerance = 0.01f; // 10 ms of diference
    if (playState == PlaybackState::Paused || playState == PlaybackState::Stopped) {
        //using special function to compare, since direct floating point comparison won't work
        if (std::abs(getPlaybackPosition() - lastClickedPlaybackPosition) < tolerance) {
            resetPlaybackPosition();
        } else {
            requestPlaybackPosition(lastClickedPlaybackPosition);
        }
        return;
    }
}

/**
 * @brief Handles the press of the pause button
 */
void AppController::pauseBtnPressed() const {
    //If audio is playing, pause playback. Otherwise, do nothing
    if (audioEngine.getPlaybackState() == PlaybackState::Playing) {
        pausePlayback();
        return;
    }
}

/**
 * Request new volume to the audio engine.
 * @param newValue The value that the slider changed to.
 */
void AppController::volumeSliderChanged(const double newValue) const {
    const auto gainToRequest = static_cast<float>(newValue / 100);
    audioEngine.setVolume(gainToRequest);
}

/**
 *
 * @param newTime The playback position requested, inputted as a string.
 * It will take different formats of time and parse it as a valid
 * playback position if decipherable.
 */
void AppController::timeLabelEdited(const juce::String &newTime) const {
    requestPlaybackPosition(parseTimeString(newTime));
    /*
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
    */
}

// Returns milliseconds as a double, or -1.0 on parse failure
double AppController::parseTimeString(const juce::String &input) {
    juce::String s = input.trim();

    // --- Tokenize on ':' ---
    juce::StringArray tokens;
    tokens.addTokens(s, ":", "");

    // Remove empty tokens from things like leading/trailing colons
    for (int i = tokens.size() - 1; i >= 0; --i)
        if (tokens[i].trim().isEmpty())
            tokens.remove(i);

    if (tokens.isEmpty() || tokens.size() > 3)
        return -1.0;

    // Validate all tokens are numeric
    for (const auto &t: tokens)
        if (!t.trim().containsOnly("0123456789"))
            return -1.0;

    int minutes = 0, seconds = 0, millis = 0;

    // --- Interpret based on token count ---
    // 1 token:  treat as raw milliseconds          e.g. "5400"
    // 2 tokens: treat as seconds:millis            e.g. "10:960"
    // 3 tokens: treat as minutes:seconds:millis    e.g. "00:10:960"
    if (tokens.size() == 1) {
        millis = tokens[0].trim().getIntValue();
    } else if (tokens.size() == 2) {
        seconds = tokens[0].trim().getIntValue();
        millis = tokens[1].trim().getIntValue();
    } else // 3 tokens
    {
        minutes = tokens[0].trim().getIntValue();
        seconds = tokens[1].trim().getIntValue();
        millis = tokens[2].trim().getIntValue();
    }

    // --- Range validation ---
    if (seconds >= 60 || millis >= 1000)
        return -1.0;
    // minutes is unbounded — a long file could be 90+ minutes

    return static_cast<double>((minutes * 60 + seconds) * 1000 + millis);
}

void AppController::loadFile() {
    chooser = std::make_unique<juce::FileChooser>("Select a Wave file to play...",
                                                  juce::File{},
                                                  "*.wav,*.mp3"); // [7]
    auto chooserFlags = juce::FileBrowserComponent::openMode
                        | juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser &fc) {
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
                appSettings.setFilePath(file.getFullPathName());
                lastClickedPlaybackPosition = -1.0;
                isLooping = false;
                sendChangeMessage();
            }
        }
    });

}

/**
 *
 * @param k Reference to the key pressed
 * @return Returns true if press was handled/consumed by the function.
 */
bool AppController::keyPressHandler(const juce::KeyPress &k) {
    if (appSettings.getFileLoadedFlag() == 0)
        return false;

    if (k.getKeyCode() == togglePlaybackKey) {
        togglePlayback();
        return true;
    }

    if (k.getKeyCode() == customRewindKey) {
        rewindKeyDown = true;
        lastPressedDirection = -1;
    } else if (k.getKeyCode() == customFastForwardKey) {
        fastForwardKeyDown = true;
        lastPressedDirection = +1;
    } else
        return false;

    updateScrubState();
    return true;
}

bool AppController::keyStateChanged(bool isKeyDown) {
    rewindKeyDown = juce::KeyPress::isKeyCurrentlyDown(customRewindKey);
    fastForwardKeyDown = juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey);

    updateScrubState();
    return true;
}


void AppController::updateScrubState() {
    int newDirection = 0;

    if (rewindKeyDown && fastForwardKeyDown) {
        // Both down → last pressed wins
        newDirection = lastPressedDirection;
    } else if (rewindKeyDown) {
        newDirection = -1;
    } else if (fastForwardKeyDown) {
        newDirection = +1;
    }

    if (newDirection != 0) {
        scrubDirection = newDirection;

        if (playheadMode != PlayheadMode::Scrubbing) {
            keyboardScrubbing = true;
            setPlayheadMode(PlayheadMode::Scrubbing);

            wasPlaying = (audioEngine.getPlaybackState() == PlaybackState::Playing);
        }
    } else {
        // No keys held → exit scrubbing, plus ensure we were keyboard scrubbing, saw a bug loading a file otherwise
        if (playheadMode == PlayheadMode::Scrubbing && keyboardScrubbing) {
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
