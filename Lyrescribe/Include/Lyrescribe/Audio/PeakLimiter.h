#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <vector>

/**
 * Transparent, stereo-linked lookahead peak limiter with a hard guarantee: output never exceeds
 * the ceiling. (juce::dsp::Limiter isn't used because it applies fixed make-up gain - it would
 * make the music louder - and then hard-clips.)
 *
 * How the guarantee works: the signal is delayed by exactly L samples. The gain needed for each incoming
 * sample (ceiling / |peak|, at most 1) goes through a running minimum over L + 1 samples and then
 * a moving average over L + 1 samples. When a peak reaches the output, every value in the average
 * is already <= its required gain, so the gain applied to it is too. The average turns gain
 * changes into smooth ramps (no clicks); a one-pole release then lets the gain recover slowly.
 * Signals below the ceiling pass through bit-exact (just delayed by ~1.5 ms).
 *
 * prepare() on the message thread with audio stopped (or from prepareToPlay); process() on the
 * audio thread, never allocates.
 */
class PeakLimiter {
public:
	void prepare(double sampleRate, int numChannelsIn) {
		numChannels = juce::jmax(1, numChannelsIn);
		lookahead = juce::jmax(1, static_cast<int>(std::lround(sampleRate * lookaheadSeconds)));
		windowLength = lookahead + 1;
		delay.setSize(numChannels, lookahead); // read-then-write at one index = a delay of exactly L
		// One spare slot so a full deque never looks empty (head == tail).
		queueCapacity = windowLength + 1;
		minQueueValues.assign(static_cast<size_t>(queueCapacity), 1.0f);
		minQueueIndices.assign(static_cast<size_t>(queueCapacity), 0);
		averageWindow.assign(static_cast<size_t>(windowLength), 1.0f);
		releaseCoefficient = static_cast<float>(std::exp(-1.0 / (releaseSeconds * sampleRate)));
		reset();
	}

	void reset() {
		delay.clear();
		writeIndex = 0;
		sampleCounter = 0;
		queueHead = queueTail = 0;
		std::fill(averageWindow.begin(), averageWindow.end(), 1.0f);
		averageSum = static_cast<double>(windowLength);
		averageIndex = 0;
		gain = 1.0f;
	}

	/** Peak ceiling as linear gain (e.g. 0.944 = -0.5 dBFS). */
	void setCeiling(float linearCeiling) { ceiling = juce::jlimit(0.01f, 1.0f, linearCeiling); }
	/** When disabled the signal still goes through the delay (so toggling never jumps in time). */
	void setEnabled(bool shouldBeEnabled) { enabled = shouldBeEnabled; }
	int getLatencySamples() const { return lookahead; }
	float getCurrentGain() const { return gain; }

	void process(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept {
		const int channels = juce::jmin(numChannels, buffer.getNumChannels());
		for (int i = startSample; i < startSample + numSamples; ++i) {
			float peak = 0.0f;
			for (int c = 0; c < channels; ++c)
				peak = juce::jmax(peak, std::abs(buffer.getSample(c, i)));
			const float required = (enabled && peak > ceiling) ? ceiling / peak : 1.0f;

			// Running minimum of `required` over the last windowLength samples (monotonic deque).
			pushMin(required);
			const float held = minQueueValues[static_cast<size_t>(queueHead)];
			// Moving average of the held minimum: ramps instead of steps.
			averageSum += static_cast<double>(held) - averageWindow[static_cast<size_t>(averageIndex)];
			averageWindow[static_cast<size_t>(averageIndex)] = held;
			averageIndex = (averageIndex + 1) % windowLength;
			const float smoothed = static_cast<float>(averageSum / windowLength);
			// Attack is the average itself; release recovers with a one-pole curve.
			gain = smoothed < gain ? smoothed : smoothed + (gain - smoothed) * releaseCoefficient;

			for (int c = 0; c < channels; ++c) {
				const float in = buffer.getSample(c, i);
				const float delayed = delay.getSample(c, writeIndex);
				delay.setSample(c, writeIndex, in);
				// The clamp is a safety net against rounding; the gain already guarantees it.
				const float out = enabled ? juce::jlimit(-ceiling, ceiling, delayed * gain) : delayed;
				buffer.setSample(c, i, out);
			}
			writeIndex = (writeIndex + 1) % lookahead;
			++sampleCounter;
		}
	}

private:
	void pushMin(float value) {
		// Expire the front if it left the window, drop larger values from the back, add this one.
		if (queueHead != queueTail && minQueueIndices[static_cast<size_t>(queueHead)] <= sampleCounter - windowLength)
			queueHead = next(queueHead);
		while (queueTail != queueHead && minQueueValues[static_cast<size_t>(previous(queueTail))] >= value)
			queueTail = previous(queueTail);
		minQueueValues[static_cast<size_t>(queueTail)] = value;
		minQueueIndices[static_cast<size_t>(queueTail)] = sampleCounter;
		queueTail = next(queueTail);
	}
	int next(int i) const { return (i + 1) % queueCapacity; }
	int previous(int i) const { return (i + queueCapacity - 1) % queueCapacity; }

	static constexpr double lookaheadSeconds = 0.0015;
	static constexpr double releaseSeconds = 0.08;

	int numChannels = 2, lookahead = 64, windowLength = 65, queueCapacity = 66;
	juce::AudioBuffer<float> delay;
	int writeIndex = 0;
	juce::int64 sampleCounter = 0;
	std::vector<float> minQueueValues;
	std::vector<juce::int64> minQueueIndices;
	int queueHead = 0, queueTail = 0;
	std::vector<float> averageWindow;
	double averageSum = 0.0;
	int averageIndex = 0;
	float gain = 1.0f, ceiling = 0.944f, releaseCoefficient = 0.999f;
	bool enabled = true;
};
