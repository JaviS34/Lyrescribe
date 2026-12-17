#include "Audio/AudioEngine.h"



//! [prepareToPlay]
void AudioEngine::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
	transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
	timeStretcher.prepare(sampleRate, 2, samplesPerBlockExpected);
	previewSynth.prepare(sampleRate, samplesPerBlockExpected);
	deviceSampleRate = sampleRate;
	limiter.prepare(sampleRate, 2);
	limiter.setCeiling(juce::Decibels::decibelsToGain(limiterCeilingDb));
	duckGain = 1.0f;
	duckAttackCoeff = static_cast<float>(1.0 - std::exp(-1.0 / (duckAttackSeconds * sampleRate)));
	duckReleaseCoeff = static_cast<float>(1.0 - std::exp(-1.0 / (duckReleaseSeconds * sampleRate)));
	previewSounding = false;
}
//! [prepareToPlay]

//! [getNextAudioBlock]
void AudioEngine::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
	if (readerSource.get() == nullptr)
	{
		bufferToFill.clearActiveBufferRegion();
		renderOutputStage(bufferToFill); // the piano preview works without a file too
		return;
	}

	const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;

	// Transport -> time-stretch (bypassed at 100%) -> output stage.
	timeStretcher.process(transportSource, bufferToFill);

	// Publish what is *heard* at the start of this buffer, and when, for
	// getEstimatedPlaybackPositionSeconds(): the read position minus the stretcher's latency,
	// minus this buffer's worth of file time.
	const double speed = timeStretcher.getSpeed();
	const double blockSeconds = bufferToFill.numSamples / juce::jmax(1.0, deviceSampleRate);
	const double position = transportSource.isPlaying()
		? transportSource.getCurrentPosition() - timeStretcher.getLatencySeconds() - blockSeconds * speed
		: getPlaybackPositionSeconds();
	clockSequence.fetch_add(1, std::memory_order_acq_rel);
	clockPositionSeconds.store(juce::jmax(0.0, position), std::memory_order_relaxed);
	clockTimeSeconds.store(now, std::memory_order_relaxed);
	clockSpeed.store(speed, std::memory_order_relaxed);
	clockSequence.fetch_add(1, std::memory_order_release);
	clockStale.store(false, std::memory_order_release);

	renderOutputStage(bufferToFill);
}

void AudioEngine::renderOutputStage(const juce::AudioSourceChannelInfo& info)
{
	auto& buffer = *info.buffer;
	const int start = info.startSample, count = info.numSamples;

	// 1. Duck the music while a preview note sounds (one-pole: fast down, slow back up).
	const float duckTarget = (duckingEnabled.load(std::memory_order_relaxed) && previewSounding)
	                       ? juce::Decibels::decibelsToGain(duckDepthDb) : 1.0f;
	if (duckGain != duckTarget || duckTarget != 1.0f) {
		const float coeff = duckTarget < duckGain ? duckAttackCoeff : duckReleaseCoeff;
		for (int i = start; i < start + count; ++i) {
			duckGain += (duckTarget - duckGain) * coeff;
			for (int c = 0; c < buffer.getNumChannels(); ++c)
				buffer.setSample(c, i, buffer.getSample(c, i) * duckGain);
		}
		if (std::abs(duckGain - duckTarget) < 1.0e-4f) duckGain = duckTarget;
	}

	// 2. Preview tone on top.
	previewSounding = previewSynth.renderAdding(buffer, start, count);

	// 3. Peak limiter (always in the path so toggling it can't jump; disabled = pure delay).
	limiter.setEnabled(limiterEnabled.load(std::memory_order_relaxed));
	limiter.process(buffer, start, count);
	limiterReductionDb.store(-juce::Decibels::gainToDecibels(limiter.getCurrentGain(), -60.0f), std::memory_order_relaxed);
}

double AudioEngine::getEstimatedPlaybackPositionSeconds() const
{
	if (!transportSource.isPlaying() || clockStale.load(std::memory_order_acquire))
		return getPlaybackPositionSeconds();

	double position = 0.0, time = 0.0, speed = 1.0;
	for (;;) {
		const auto before = clockSequence.load(std::memory_order_acquire);
		position = clockPositionSeconds.load(std::memory_order_relaxed);
		time = clockTimeSeconds.load(std::memory_order_relaxed);
		speed = clockSpeed.load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if ((before & 1u) == 0 && before == clockSequence.load(std::memory_order_relaxed))
			break;
	}

	// Don't run away if the audio callback stalls: extrapolate at most a little past the buffer.
	constexpr double maxExtrapolationSeconds = 0.1;
	const double elapsed = juce::Time::getMillisecondCounterHiRes() * 0.001 - time;
	return juce::jmin(position + juce::jlimit(0.0, maxExtrapolationSeconds, elapsed) * speed, fileLengthInSeconds);
}
//! [getNextAudioBlock]

//! [releaseResources]
void AudioEngine::releaseResources()
{
	transportSource.releaseResources();
}

/**
 *
 * @return Returns the current transport source position in seconds.
 */
double AudioEngine::getPlaybackPositionSeconds() const {
	// The audible position: what the stretcher is reading minus its latency. Right after a seek
	// (before the audio thread has re-aligned) it's simply where we asked to go.
	if (timeStretcher.isRealignPending())
		return pendingPositionSeconds.load(std::memory_order_relaxed);
	return juce::jlimit(0.0, juce::jmax(0.0, fileLengthInSeconds),
	                    transportSource.getCurrentPosition() - timeStretcher.getLatencySeconds());
}

/**
 *
 * @param time The time in seconds to set transport source position to.
 * @return always returns true TODO need to make that handle errors.
 */
bool AudioEngine::setPlaybackPositionSeconds(double time) {
	DBG("File length: " << fileLengthInSeconds);
	if (time > fileLengthInSeconds) {
		time = fileLengthInSeconds;
	}

	if (time < 0) {
		time = 0;
	}
	pendingPositionSeconds.store(time, std::memory_order_relaxed);
	transportSource.setPosition(time);
	timeStretcher.requestRealign();
	markClockStale();
	return true;
}


//==============================Playback Functions=====================================


void AudioEngine::requestStart() {
	playbackState = PlaybackState::Starting;
	startPlayback();
}

void AudioEngine::requestStop() {
	//TODO move these checks to app controller
	playbackState = PlaybackState::Stopping;
	stopPlayback();
}

/**
 * Requests volume change to the audio engine
 * @param requestedVolume must be a value between 0 and 200
 * else it will be coerced to that range.
 */
void AudioEngine::setVolume(const float requestedVolume)
{
	//WARNING!!!! Potential for distortion. Ensure we always subtract -6dB to have headroom.
	auto gainWanted = juce::jlimit<float>(0.0, 2.0, requestedVolume);
	float dB = juce::Decibels::gainToDecibels(gainWanted);

	//basically always running at -6db
	transportSource.setGain(juce::Decibels::decibelsToGain(dB - 6.0f));
}


//===========================================

//Private functions==========================


void AudioEngine::stopPlayback() {
	transportSource.stop();
	markClockStale();
}
void AudioEngine::startPlayback() {
	//TODO this probably should be handled somewhere else
	if (fileLoaded) {
		// Resume exactly where playback was heard to stop (the stretcher reads ahead of that).
		if (timeStretcher.getLatencySeconds() > 0.0 || timeStretcher.isRealignPending()) {
			const double resumeAt = getPlaybackPositionSeconds();
			pendingPositionSeconds.store(resumeAt, std::memory_order_relaxed);
			transportSource.setPosition(resumeAt);
			timeStretcher.requestRealign();
		}
		markClockStale();
		transportSource.start();
	}
}


void AudioEngine::changeListenerCallback(juce::ChangeBroadcaster *source) {
	if (source == &transportSource) {
		//Playing audio?
		if (isPlaying()) {
			playbackState = (PlaybackState::Playing);
			DBG("State: Playing");
		}
		//Not playing audio:
		else {
			//Were we trying to stop?
			if (playbackState == PlaybackState::Stopping) {
				//Stopped needs to be coupled to playback position of 0
				playbackState = (PlaybackState::Stopped);
				DBG("State: Stopped");
			}
			//stopped while we were playing, either an error or reached the end of the stream
			else if (playbackState == PlaybackState::Playing) {
				playbackState = (PlaybackState::Stopped);
				DBG("Reached end of file or error occurred during playback.");
			}
		}
		//update our state
		sendChangeMessage();
	}
}



bool AudioEngine::loadFile(const juce::File& file)
{

	auto* reader = formatManager.createReaderFor(file);                 // [10]

	if (reader != nullptr)
	{
		fileLoaded = false;
		auto newSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);   // [11]
		//should handle resetting position to 0
		transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);       // [12]
		markClockStale();
		//TODO investigate release vs reset                                                     // [13]
		readerSource.reset(newSource.release());                                          // [14]
		//Build the waveform peak data in the background (reads the file with its own reader).
		//TODO relocate this logic out of the engine. This is really visuals, not audio itself
		waveformPeaks.loadFile(file);
		fileName = (file.getFileNameWithoutExtension());
		//TODO may need to consolidate these two places
		fileLengthInSeconds = transportSource.getLengthInSeconds();
		//loaded correctly
		fileLoaded = true;
		return true;
	}
	return false;
}

/**
 * Closing a file = undoing everything loadFile() set up, in the reverse order:
 *  1. stop the transport so the audio thread stops pulling samples;
 *  2. detach the transport from the reader source (setSource(nullptr) takes the transport's
 *     lock, so the audio callback can never touch the source after this returns);
 *  3. destroy the AudioFormatReaderSource - it owns the AudioFormatReader, which owns the
 *     file stream, so this is what actually releases the file handle;
 *  4. clear the waveform peaks (stops their background reader thread, frees the memory);
 *  5. reset our own bookkeeping and tell listeners.
 * Doing (3) before (2) would leave the audio thread holding a dangling pointer.
 */
void AudioEngine::unloadFile()
{
	transportSource.stop();
	transportSource.setSource(nullptr);
	markClockStale();
	readerSource.reset();
	waveformPeaks.clear();

	fileLoaded = false;
	fileName = {};
	fileLengthInSeconds = 0.0;
	playbackState = PlaybackState::Stopped;
	sendChangeMessage();
}
