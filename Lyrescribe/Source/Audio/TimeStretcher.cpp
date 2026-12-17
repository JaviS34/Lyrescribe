#include "Audio/TimeStretcher.h"

#include <signalsmith-stretch/signalsmith-stretch.h>

#include <cmath>

struct TimeStretcher::Impl {
	signalsmith::stretch::SignalsmithStretch<float> stretch;
};

TimeStretcher::TimeStretcher() : impl(std::make_unique<Impl>()) {}
TimeStretcher::~TimeStretcher() = default;

void TimeStretcher::prepare(double newSampleRate, int numChannels, int maxBlockSize) {
	sampleRate = newSampleRate;
	channels = juce::jmax(1, numChannels);
	// splitComputation spreads each spectral block's work over several callbacks (+1 interval of
	// latency) instead of spiking the audio thread once per block.
	impl->stretch.presetDefault(channels, static_cast<float>(sampleRate), true);
	maxBlock = juce::jmax(1, maxBlockSize);
	const int worstCaseInput = static_cast<int>(std::ceil(maxBlock * maxSpeed))
	                         + impl->stretch.inputLatency()
	                         + static_cast<int>(std::ceil(maxSpeed * impl->stretch.outputLatency())) + 64;
	input.setSize(channels, worstCaseInput);
	output.setSize(channels, maxBlock);
	fadeBuffer.setSize(maxOutputChannels, maxBlock);
	inputRemainder = 0.0;
	active = false;
	hasStretchedOutput = false;
	latencySeconds.store(0.0, std::memory_order_relaxed);
	realignPending.store(true, std::memory_order_release);
}

void TimeStretcher::updateLatency(double speed) {
	const double samples = active ? impl->stretch.inputLatency() + speed * impl->stretch.outputLatency() : 0.0;
	latencySeconds.store(samples / sampleRate, std::memory_order_relaxed);
}

void TimeStretcher::readSource(juce::PositionableAudioSource& source, int numSamples) {
	jassert(numSamples <= input.getNumSamples());
	// In pieces no larger than the prepared block: a bigger request makes the transport's resampler
	// (used when the file's rate differs from the device's) reallocate on the audio thread.
	for (int done = 0; done < numSamples;) {
		const int count = juce::jmin(maxBlock, numSamples - done);
		juce::AudioSourceChannelInfo read(&input, done, count);
		source.getNextAudioBlock(read);
		done += count;
	}
	lastReadEnd = source.getNextReadPosition();
}

void TimeStretcher::realign(juce::PositionableAudioSource& source, double speed) {
	// Align output with the source's current position: consumes input latency + pre-roll, so the
	// next sample out is exactly the sample at that position.
	auto& stretch = impl->stretch;
	const int seekLength = juce::jmin(input.getNumSamples(), static_cast<int>(stretch.outputSeekLength(static_cast<float>(speed))));
	readSource(source, seekLength);
	stretch.outputSeek(input.getArrayOfReadPointers(), seekLength);
	inputRemainder = 0.0;
	hasStretchedOutput = true;
}

void TimeStretcher::renderStretched(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest,
                                    int start, int n, double speed) {
	// Pull speed * N input samples per N output samples (fractions carried over).
	const double wanted = n * speed + inputRemainder;
	const int inputCount = juce::jmin(input.getNumSamples(), static_cast<int>(wanted));
	inputRemainder = wanted - inputCount;
	readSource(source, inputCount);
	impl->stretch.process(input.getArrayOfReadPointers(), inputCount, output.getArrayOfWritePointers(), n);
	for (int c = 0; c < dest.getNumChannels(); ++c)
		dest.copyFrom(c, start, output, juce::jmin(c, channels - 1), 0, n);
}

void TimeStretcher::renderBypass(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest, int start, int n) {
	juce::AudioSourceChannelInfo info(&dest, start, n);
	source.getNextAudioBlock(info);
	lastReadEnd = source.getNextReadPosition();
}

void TimeStretcher::crossfadeFromPrevious(juce::AudioBuffer<float>& dest, int start, int n) {
	// Both signals start at the same audible time, so a linear (equal-gain) fade has no level bump.
	const int fadeChannels = juce::jmin(dest.getNumChannels(), fadeBuffer.getNumChannels());
	for (int c = 0; c < fadeChannels; ++c) {
		auto* out = dest.getWritePointer(c, start);
		const auto* old = fadeBuffer.getReadPointer(c);
		for (int i = 0; i < n; ++i) {
			const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
			out[i] = old[i] + (out[i] - old[i]) * t;
		}
	}
}

void TimeStretcher::process(juce::PositionableAudioSource& source, const juce::AudioSourceChannelInfo& info) {
	// Larger-than-prepared blocks are done in chunks so nothing allocates on the audio thread.
	for (int done = 0; done < info.numSamples;) {
		const int n = juce::jmin(maxBlock, info.numSamples - done);
		processChunk(source, *info.buffer, info.startSample + done, n);
		done += n;
	}
}

void TimeStretcher::processChunk(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest, int start, int n) {
	const double speed = targetSpeed.load(std::memory_order_relaxed);
	const bool wantActive = std::abs(speed - 1.0) > 1.0e-4;
	// fadeBuffer gets the "previous" path's audio for this chunk when the path changes; the new
	// path is rendered into dest and faded in over the chunk, so switching never cuts the waveform.
	auto previous = [this, n]() -> juce::AudioBuffer<float>& { fadeBuffer.clear(0, n); return fadeBuffer; };

	if (wantActive && !active) {
		// 100% -> stretched: previous = plain playback from here; new = stretcher aligned to the same spot.
		const auto position = source.getNextReadPosition();
		renderBypass(source, previous(), 0, n);
		source.setNextReadPosition(position);
		active = true;
		realignPending.store(false, std::memory_order_release);
		realign(source, speed);
		updateLatency(speed);
		renderStretched(source, dest, start, n, speed);
		crossfadeFromPrevious(dest, start, n);
		return;
	}

	if (!wantActive && active) {
		// stretched -> 100%: previous = the stretcher's continuing output; new = plain playback from
		// what is being heard (the source reads ahead of it by the latency).
		const auto heard = juce::jmax<juce::int64>(0, source.getNextReadPosition()
		                                              - static_cast<juce::int64>(std::llround(getLatencySeconds() * sampleRate)));
		const bool seekWaiting = realignPending.exchange(false, std::memory_order_acq_rel);
		const auto target = seekWaiting ? source.getNextReadPosition() : heard;
		if (seekWaiting)
			source.setNextReadPosition(lastReadEnd); // the old stream continues where it was
		renderStretched(source, previous(), 0, n, speed);
		source.setNextReadPosition(target);
		active = false;
		hasStretchedOutput = false;
		updateLatency(speed);
		renderBypass(source, dest, start, n);
		crossfadeFromPrevious(dest, start, n);
		return;
	}

	if (!active) {
		realignPending.store(false, std::memory_order_release);
		updateLatency(speed);
		renderBypass(source, dest, start, n);
		return;
	}

	if (realignPending.exchange(false, std::memory_order_acq_rel)) {
		// Seek / loop wrap / play while stretched: fade from the old stream into the new position.
		const auto target = source.getNextReadPosition();
		const bool fade = hasStretchedOutput;
		if (fade) {
			source.setNextReadPosition(lastReadEnd);
			renderStretched(source, previous(), 0, n, speed);
			source.setNextReadPosition(target);
		}
		realign(source, speed);
		updateLatency(speed);
		renderStretched(source, dest, start, n, speed);
		if (fade)
			crossfadeFromPrevious(dest, start, n);
		return;
	}

	updateLatency(speed);
	renderStretched(source, dest, start, n, speed);
}
