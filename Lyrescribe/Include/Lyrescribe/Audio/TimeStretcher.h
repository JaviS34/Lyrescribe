#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>
#include <memory>

/**
 * Pitch-preserving playback speed, between the transport and the output stage.
 *
 * Uses Signalsmith Stretch (MIT; spectral, phase-vocoder family with transient handling - currently
 * the best-sounding permissively licensed stretcher). At exactly 100% it is bypassed, so normal
 * playback is bit-exact with no added latency.
 *
 * Time bookkeeping: the transport's position is where the stretcher is *reading*. What you hear lags
 * that by getLatencySeconds() of file time (input latency + output latency scaled by the speed), so
 * AudioEngine subtracts it to report the audible position. After any jump (play, seek, loop wrap,
 * entering stretch mode) the stretcher is re-aligned with outputSeek(), so the first sample heard is
 * exactly the requested position (no pre-roll gap).
 *
 * Every switch (100% <-> stretched, and jumps while stretched) renders the outgoing path for one more
 * block and crossfades it into the incoming one, so changing speed or seeking never clicks.
 *
 * Threads: setSpeed()/requestRealign() from any thread; process() on the audio thread only;
 * prepare() from prepareToPlay.
 */
class TimeStretcher {
public:
	TimeStretcher();
	~TimeStretcher();

	static constexpr double minSpeed = 0.25, maxSpeed = 2.0;

	void prepare(double sampleRate, int numChannels, int maxBlockSize);

	void setSpeed(double speed) { targetSpeed.store(juce::jlimit(minSpeed, maxSpeed, speed), std::memory_order_relaxed); }
	double getSpeed() const { return targetSpeed.load(std::memory_order_relaxed); }

	/** The source position was moved: align the next output to it (next audio block). */
	void requestRealign() { realignPending.store(true, std::memory_order_release); }
	bool isRealignPending() const { return realignPending.load(std::memory_order_acquire); }

	/** File time between what is being read and what is being heard (0 when bypassed). */
	double getLatencySeconds() const { return latencySeconds.load(std::memory_order_relaxed); }

	/** Pulls audio from `source` at the current speed and writes `info` (audio thread). */
	void process(juce::PositionableAudioSource& source, const juce::AudioSourceChannelInfo& info);

private:
	static constexpr int maxOutputChannels = 8;

	void processChunk(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest, int start, int n);
	void readSource(juce::PositionableAudioSource& source, int numSamples);
	void realign(juce::PositionableAudioSource& source, double speed);
	void renderStretched(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest, int start, int n, double speed);
	void renderBypass(juce::PositionableAudioSource& source, juce::AudioBuffer<float>& dest, int start, int n);
	void crossfadeFromPrevious(juce::AudioBuffer<float>& dest, int start, int n);
	void updateLatency(double speed);

	struct Impl; // hides the Signalsmith template from every includer
	std::unique_ptr<Impl> impl;

	std::atomic<double> targetSpeed { 1.0 };
	std::atomic<bool> realignPending { false };
	std::atomic<double> latencySeconds { 0.0 };

	juce::AudioBuffer<float> input, output;
	juce::AudioBuffer<float> fadeBuffer; // outgoing path's audio during a switch
	juce::int64 lastReadEnd = 0;         // where the current stream reads next (to finish it during a fade)
	bool hasStretchedOutput = false;     // the stretcher has a running stream that can be faded out
	int maxBlock = 512;
	double sampleRate = 44100.0;
	int channels = 2;
	double inputRemainder = 0.0; // fractional input samples carried between blocks
	bool active = false;         // false = bypass (speed is exactly 1)

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimeStretcher)
};
