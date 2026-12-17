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
	const int worstCaseInput = static_cast<int>(std::ceil(maxBlockSize * maxSpeed))
	                         + impl->stretch.inputLatency()
	                         + static_cast<int>(std::ceil(maxSpeed * impl->stretch.outputLatency())) + 64;
	input.setSize(channels, worstCaseInput);
	maxBlock = juce::jmax(1, maxBlockSize);
	output.setSize(channels, maxBlock);
	inputRemainder = 0.0;
	active = false;
	latencySeconds.store(0.0, std::memory_order_relaxed);
	realignPending.store(true, std::memory_order_release);
}

void TimeStretcher::updateLatency(double speed) {
	const double samples = active ? impl->stretch.inputLatency() + speed * impl->stretch.outputLatency() : 0.0;
	latencySeconds.store(samples / sampleRate, std::memory_order_relaxed);
}

void TimeStretcher::readSource(juce::PositionableAudioSource& source, int numSamples) {
	jassert(numSamples <= input.getNumSamples());
	juce::AudioSourceChannelInfo read(&input, 0, numSamples);
	source.getNextAudioBlock(read);
}

void TimeStretcher::process(juce::PositionableAudioSource& source, const juce::AudioSourceChannelInfo& info) {
	const double speed = targetSpeed.load(std::memory_order_relaxed);
	const bool wantActive = std::abs(speed - 1.0) > 1.0e-4;

	if (wantActive != active) {
		if (active) {
			// Back to 100%: rewind the source to what is being heard so nothing is skipped.
			const auto rewind = static_cast<juce::int64>(std::llround(getLatencySeconds() * sampleRate));
			source.setNextReadPosition(juce::jmax<juce::int64>(0, source.getNextReadPosition() - rewind));
			active = false;
		} else {
			active = true;
			realignPending.store(true, std::memory_order_release);
		}
	}

	if (!active) {
		realignPending.store(false, std::memory_order_release);
		updateLatency(speed);
		source.getNextAudioBlock(info);
		return;
	}

	auto& stretch = impl->stretch;
	if (realignPending.exchange(false, std::memory_order_acq_rel)) {
		// Align output with the source's current position: consumes input latency + pre-roll.
		const int seekLength = juce::jmin(input.getNumSamples(), static_cast<int>(stretch.outputSeekLength(static_cast<float>(speed))));
		readSource(source, seekLength);
		stretch.outputSeek(input.getArrayOfReadPointers(), seekLength);
		inputRemainder = 0.0;
	}
	updateLatency(speed);

	// Pull speed * N input samples per N output samples (fractions carried over). Larger-than-
	// prepared blocks are done in chunks so nothing allocates on the audio thread.
	for (int done = 0; done < info.numSamples;) {
		const int n = juce::jmin(maxBlock, info.numSamples - done);
		const double wanted = n * speed + inputRemainder;
		const int inputCount = juce::jmin(input.getNumSamples(), static_cast<int>(wanted));
		inputRemainder = wanted - inputCount;
		readSource(source, inputCount);
		stretch.process(input.getArrayOfReadPointers(), inputCount, output.getArrayOfWritePointers(), n);

		for (int c = 0; c < info.buffer->getNumChannels(); ++c)
			info.buffer->copyFrom(c, info.startSample + done, output, juce::jmin(c, channels - 1), 0, n);
		done += n;
	}
}
