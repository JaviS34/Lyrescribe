//
// Created by Javier Sauceda on 2/11/26.
//

#include "Playback/AppController.h"

#include "GLOBAL_CONSTANTS.h"
#include "Util/TimeFormat.h"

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
            updateVisualPlayhead(); // fallback; normally driven per display frame
            //Looping logic
            if (enginePos > loopStartPosition &&
                enginePos < loopEndPosition &&
                !insideLoopRegion && (audioEngine.getPlaybackState() == PlaybackState::Playing)) {
                insideLoopRegion = true;
            }
            if (insideLoopRegion && isLooping && enginePos >= loopEndPosition) {
                if (smoothLooping) {
                    pausePlayback();
                    requestPlaybackPosition(loopStartPosition);
                    startPlayback();
                } else
                    requestPlaybackPosition(loopStartPosition);
            }
            break;

        case PlayheadMode::Scrubbing:
            insideLoopRegion = false;
            updateVisualPlayhead(); // fallback for keyboard-scrub gliding when frames aren't arriving
            break;
        case PlayheadMode::AnimatingSeek:
            break;
    }
}


void AppController::updateVisualPlayhead(double frameTimestampSeconds) {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    double dt = 0.0;
    if (frameTimestampSeconds >= 0.0) {
        // Frame-driven: step by the display's real frame period. Vblank callbacks reach the
        // message thread unevenly (~3-14 ms apart at 120 Hz), but frames are presented on a
        // fixed cadence, so stepping by frame timestamps keeps on-screen motion even.
        dt = lastFrameTimestampSeconds >= 0.0 ? frameTimestampSeconds - lastFrameTimestampSeconds : 0.0;
        lastFrameTimestampSeconds = frameTimestampSeconds;
        lastFrameDrivenUpdateSeconds = now;
    } else {
        // Timer fallback: only while frames aren't arriving, so the two paths never double-step.
        if (now - lastFrameDrivenUpdateSeconds < 0.05)
            return;
        dt = now - lastVisualUpdateSeconds;
        lastFrameTimestampSeconds = -1.0;
    }
    dt = juce::jlimit(0.0, 0.1, dt);
    lastVisualUpdateSeconds = now;

    // Keyboard scrub: the target moves (one tick per tap, continuously while held) and the playhead
    // eases toward it, so a tap is a quick visible glide and taps/holds blend into each other.
    const double easeTau = LyreGlobals::SCRUB_STEP_ANIMATION_SECONDS / 3.0; // ~95% settled after the duration
    const double easeAmount = 1.0 - std::exp(-dt / easeTau);
    if (playheadMode == PlayheadMode::Scrubbing && keyboardScrubbing) {
        const double held = now - scrubKeyDownSeconds - LyreGlobals::SCRUB_HOLD_DELAY_SECONDS;
        if (scrubDirection != 0 && held > 0.0) {
            // Start at about the speed of tapping (one tick per hold delay), ramp to full speed.
            const double tapRate = scrubStepSeconds / LyreGlobals::SCRUB_HOLD_DELAY_SECONDS;
            const double ramp = juce::jmin(1.0, held / LyreGlobals::SCRUB_HOLD_RAMP_SECONDS);
            const double speed = tapRate + (juce::jmax(tapRate, scrubHoldSpeed) - tapRate) * ramp;
            scrubTargetPosition = juce::jlimit(0.0, appState.getLoadedFileLengthSeconds(),
                                               scrubTargetPosition + scrubDirection * speed * dt);
        }
        visualPlaybackPosition += (scrubTargetPosition - visualPlaybackPosition) * easeAmount;
        return;
    }

    if (playheadMode != PlayheadMode::FollowingTransport)
        return;

    const double target = audioEngine.getEstimatedPlaybackPositionSeconds();
    if (now < scrubSettleUntilSeconds) {
        // Just released a scrub: finish the glide into the committed position instead of snapping.
        visualPlaybackPosition += (target - visualPlaybackPosition) * easeAmount;
        if (std::abs(target - visualPlaybackPosition) < 1.0e-4)
            scrubSettleUntilSeconds = -1.0;
        return;
    }
    if (!audioEngine.isPlaying()) {
        visualPlaybackPosition = target; // paused/stopped: show the exact position
        return;
    }

    // Predict with wall time scaled by the playback speed, then pull a fraction of the way
    // toward the engine. Large errors are real jumps: snap.
    constexpr double snapThresholdSeconds = 0.05;
    constexpr double correction = 0.08; // per update; low enough to filter callback jitter
    const double predicted = visualPlaybackPosition + dt * audioEngine.getPlaybackSpeed();
    const double error = target - predicted;
    visualPlaybackPosition = std::abs(error) > snapThresholdSeconds ? target : predicted + error * correction;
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
    const double seconds = TimeFormat::parseTimeToSeconds(newTime);
    if (seconds < 0.0) // unparseable input; leave the playhead where it is
        return;
    requestPlaybackPosition(juce::jmin(seconds, appState.getLoadedFileLengthSeconds()));
}

void AppController::closeFile() {
    audioEngine.previewAllNotesOff(); // latched preview tones end with the file
    if (!appState.getFileLoadedFlag())
        return;

    // Leave any scrub cleanly before the transport goes away.
    keyboardScrubbing = false;
    scrubWasPlaying = false;
    scrubDirection = 0;
    playheadMode = PlayheadMode::FollowingTransport;
    previousMode = PlayheadMode::FollowingTransport;

    audioEngine.unloadFile();
    noteAnalyzer.clear(); // stops its thread and closes its own reader of the file

    // Back to the same state as a fresh launch.
    appState.setFileLoadedFlag(false);
    appState.setLoadedFileName({});
    appState.setLoadedFileLength(0.0);
    appState.setFilePath({});
    clearLoopRegion();
    lastClickedPlaybackPosition = -1.0;
    visualPlaybackPosition = 0.0;
    sendChangeMessage();
}

void AppController::loadFile() {
    chooser = std::make_unique<juce::FileChooser>("Select an audio file to play...",
                                                  juce::File{},
                                                  audioEngine.getSupportedFileWildcard()); // [7]
    auto chooserFlags = juce::FileBrowserComponent::openMode
                        | juce::FileBrowserComponent::canSelectFiles;

    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser &fc) {
        if (auto file = fc.getResult(); file != juce::File{})
            loadFile(file);
    });
}

bool AppController::loadFile(const juce::File& file) {
    if (audioEngine.getPlaybackState() == PlaybackState::Playing)
        stopPlayback();
    if (!audioEngine.loadFile(file))
        return false;
    noteAnalyzer.loadFile(file);
    appState.setFileLoadedFlag(true);
    appState.setLoadedFileName(audioEngine.getFileName());
    appState.setLoadedFileLength(audioEngine.getFileLengthInSeconds());
    appState.setFilePath(file.getFullPathName());
    lastClickedPlaybackPosition = -1.0;
    resetLoopRegion();
    sendChangeMessage();
    return true;
}

/**
 *
 * @param k Reference to the key pressed
 * @return Returns true if press was handled/consumed by the function.
 */
bool AppController::keyPressHandler(const juce::KeyPress &k) {
    if (appState.getFileLoadedFlag() == 0)
        return false;

    if (k.getKeyCode() == togglePlaybackKey) {
        togglePlayback();
        return true;
    }

    if (k.getKeyCode() != customRewindKey && k.getKeyCode() != customFastForwardKey)
        return false;

    // Key auto-repeat also arrives here: only a key that wasn't already down counts as a press, so a
    // tap is exactly one step and holding is handled by the frame-driven glide.
    updateScrubKeys(juce::KeyPress::isKeyCurrentlyDown(customRewindKey) || k.getKeyCode() == customRewindKey,
                    juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey) || k.getKeyCode() == customFastForwardKey);
    return true;
}

bool AppController::keyStateChanged(bool) {
    if (appState.getFileLoadedFlag() == 0)
        return false;
    updateScrubKeys(juce::KeyPress::isKeyCurrentlyDown(customRewindKey), juce::KeyPress::isKeyCurrentlyDown(customFastForwardKey));
    return true;
}

void AppController::setScrubScale(double stepSeconds, double visibleSeconds) {
    if (stepSeconds > 0.0)
        scrubStepSeconds = stepSeconds;
    if (visibleSeconds > 0.0)
        scrubHoldSpeed = visibleSeconds * 0.5; // half a screen per second, at any zoom
}

void AppController::updateScrubKeys(bool rewindDown, bool forwardDown) {
    const bool rewindPressed = rewindDown && !rewindKeyDown;
    const bool forwardPressed = forwardDown && !fastForwardKeyDown;
    rewindKeyDown = rewindDown;
    fastForwardKeyDown = forwardDown;
    if (rewindPressed) lastPressedDirection = -1;
    if (forwardPressed) lastPressedDirection = +1;

    int direction = 0;
    if (rewindDown && forwardDown) direction = lastPressedDirection; // both down: last pressed wins
    else if (rewindDown) direction = -1;
    else if (forwardDown) direction = +1;

    if (rewindPressed || forwardPressed) {
        stepKeyboardScrub(lastPressedDirection);
    } else if (direction == 0) {
        // All keys up: commit the scrub *target* to the transport once, and let the playhead finish
        // gliding there (setPlayheadMode() commits the visual position, so hand it the target).
        if (playheadMode == PlayheadMode::Scrubbing && keyboardScrubbing) {
            keyboardScrubbing = false;
            scrubDirection = 0;
            const double shown = visualPlaybackPosition;
            visualPlaybackPosition = scrubTargetPosition;
            setPlayheadMode(PlayheadMode::FollowingTransport);
            visualPlaybackPosition = shown;
            scrubSettleUntilSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001 + LyreGlobals::SCRUB_STEP_ANIMATION_SECONDS * 2.0;
        }
    } else if (direction != scrubDirection) {
        // One of two held keys released: keep going the other way, from a fresh hold.
        scrubDirection = direction;
        scrubKeyDownSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
    }
}

void AppController::stepKeyboardScrub(int direction) {
    if (!keyboardScrubbing) {
        // Start from what is actually playing/heard, not the smoothed on-screen playhead (which can
        // trail the real position by a few frames, so the first step looked like it went backwards).
        const double now = audioEngine.isPlaying() ? audioEngine.getEstimatedPlaybackPositionSeconds()
                                                   : audioEngine.getPlaybackPositionSeconds();
        // The transport already holds the previous scrub's target, so taps accumulate from it; if the
        // playhead is still gliding there, let it carry on from where it is instead of jumping.
        const bool settling = juce::Time::getMillisecondCounterHiRes() * 0.001 < scrubSettleUntilSeconds;
        scrubTargetPosition = now;
        if (!settling)
            visualPlaybackPosition = now;
        scrubSettleUntilSeconds = -1.0;
        keyboardScrubbing = true;
        setPlayheadMode(PlayheadMode::Scrubbing);
    }
    scrubDirection = direction;
    scrubKeyDownSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
    // Step from the target, not the animated playhead: the next tap responds immediately.
    scrubTargetPosition = juce::jlimit(0.0, appState.getLoadedFileLengthSeconds(),
                                       scrubTargetPosition + direction * scrubStepSeconds);
}

//=================Mouse-driven scrubbing=====================================
//Encapsulates exactly what WaveformDisplay's mouse handlers used to sequence
//inline: pause if currently playing, enter Scrubbing mode, track position, and
//resume playback on release if it was playing when the scrub began.

void AppController::beginMouseScrub(const double timeSeconds) {
    lastClickedPlaybackPosition = timeSeconds;
    scrubWasPlaying = (audioEngine.getPlaybackState() == PlaybackState::Playing);
    if (scrubWasPlaying)
        pausePlayback();

    setPlayheadMode(PlayheadMode::Scrubbing);
    setVisualPlaybackPosition(timeSeconds);
}

void AppController::updateMouseScrub(const double timeSeconds) {
    if (playheadMode != PlayheadMode::Scrubbing)
        return;

    setVisualPlaybackPosition(timeSeconds);
}

void AppController::endMouseScrub(const double timeSeconds) {
    setPlayheadMode(PlayheadMode::FollowingTransport);

    if (scrubWasPlaying) {
        scrubWasPlaying = false;
        startPlayback();
    }
    lastClickedPlaybackPosition = timeSeconds;
}

//=================Loop region=================================================
void AppController::setLoopRegion(double start, double end) {
    const double fileLength = appState.getLoadedFileLengthSeconds();
    if (start > end)
        std::swap(start, end);
    start = juce::jlimit(0.0, fileLength, start);
    end   = juce::jlimit(0.0, fileLength, end);

    // Keep a usable region even when both handles are dragged onto each other.
    constexpr double minLoopLength = 0.01;
    if (end - start < minLoopLength) {
        end   = juce::jmin(fileLength, start + minLoopLength);
        start = juce::jmax(0.0, end - minLoopLength);
    }

    loopStartPosition = start;
    loopEndPosition   = end;
    insideLoopRegion  = false; // re-evaluated by timerCallback against the new region
}

void AppController::clearLoopRegion() {
    loopStartPosition = 0.0;
    loopEndPosition   = 0.0;
    isLooping         = false;
    insideLoopRegion  = false;
}

void AppController::resetLoopRegion() {
    const double fileLength = appState.getLoadedFileLengthSeconds();
    setLoopRegion(0.0, juce::jmin(LyreGlobals::DEFAULT_LOOP_LENGTH, fileLength));
    isLooping = false;
}

void AppController::moveLoopRegion(double newStart) {
    const double length = loopEndPosition - loopStartPosition;
    const double fileLength = appState.getLoadedFileLengthSeconds();
    newStart = juce::jlimit(0.0, juce::jmax(0.0, fileLength - length), newStart);
    setLoopRegion(newStart, newStart + length);
}

//==============================Piano / preview==========================================
void AppController::applyAudioSettings() {
    audioEngine.setPreviewVolume(appState.getPreviewVolume());
    audioEngine.setPlaybackSpeed(appState.getPlaybackSpeed());
    noteAnalyzer.setNeuralEnabled(appState.getNeuralDetection());
    audioEngine.setDuckingEnabled(appState.getDuckingEnabled());
    audioEngine.setLimiterEnabled(appState.getLimiterEnabled());
    noteAnalyzer.setPreset(static_cast<NotePreset>(juce::jlimit(0, static_cast<int>(NotePreset::custom), appState.getNotePreset())));
}

void AppController::setPianoVisible(bool visible) {
    if (!visible)
        audioEngine.previewAllNotesOff();
    appState.setPianoVisible(visible);
}

void AppController::setNoteAnalysisSettings(const NoteAnalysisSettings& settings) {
    const bool layoutChanged = settings.showSpectrumLine != noteAnalyzer.getSettings().showSpectrumLine;
    noteAnalyzer.setCustomSettings(settings);
    appState.setNotePreset(static_cast<int>(noteAnalyzer.getPreset()));
    if (layoutChanged)
        sendChangeMessage(); // the piano panel resizes
}

void AppController::setSpectrumLineVisible(bool visible) {
    auto settings = noteAnalyzer.getSettings();
    settings.showSpectrumLine = visible;
    setNoteAnalysisSettings(settings);
}

void AppController::setNotePreset(NotePreset preset) {
    noteAnalyzer.setPreset(preset);
    appState.setNotePreset(static_cast<int>(preset));
}

void AppController::setNeuralDetection(bool enabled) {
    appState.setNeuralDetection(enabled);
    noteAnalyzer.setNeuralEnabled(enabled);
}

void AppController::setPlaybackSpeed(double speed) {
    appState.setPlaybackSpeed(speed);
    audioEngine.setPlaybackSpeed(appState.getPlaybackSpeed());
}

void AppController::setPreviewVolume(float volume01) {
    appState.setPreviewVolume(volume01);
    audioEngine.setPreviewVolume(appState.getPreviewVolume());
}

void AppController::setDuckingEnabled(bool enabled) {
    appState.setDuckingEnabled(enabled);
    audioEngine.setDuckingEnabled(enabled);
}

void AppController::setLimiterEnabled(bool enabled) {
    appState.setLimiterEnabled(enabled);
    audioEngine.setLimiterEnabled(enabled);
}
