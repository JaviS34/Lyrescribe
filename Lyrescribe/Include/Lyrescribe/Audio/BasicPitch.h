#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

/**
 * Neural note transcription with Spotify's Basic Pitch (ICASSP 2022 model, Apache-2.0), run through
 * ONNX Runtime. A whole-file background pass: the result is a "posteriorgram" - for every ~11.6 ms
 * frame, the probability (0..1) that each of the 88 piano keys is sounding.
 *
 * ONNX Runtime is loaded at runtime (dlopen) from the app bundle's Frameworks folder, so a build or
 * machine without it still runs; getStatus() then reports unavailable and the DSP detector is used.
 *
 * The windowing follows basic_pitch/inference.py exactly: audio resampled to 22050 Hz mono, 3840 zeros
 * prepended, 43844-sample windows every 36164 samples, the outer 15 frames of each window's 172 dropped.
 *
 * Threads: loadFile()/clear()/getters on the message thread; the pass runs on a low-priority thread.
 * The posteriorgram is written only before the status becomes `ready` (release) and read only after.
 */
class BasicPitch : private juce::Thread {
public:
	enum class Status { idle, running, ready, unavailable, failed };

	static constexpr int firstMidiNote = 21, numKeys = 88;
	static constexpr int sampleRate = 22050, fftHop = 256;
	static constexpr int windowSamples = sampleRate * 2 - fftHop;     // 43844
	static constexpr int overlapFrames = 30, framesPerWindow = 172;
	static constexpr int overlapSamples = overlapFrames * fftHop;      // 7680
	static constexpr int hopSamples = windowSamples - overlapSamples;  // 36164
	static constexpr int keptFramesPerWindow = framesPerWindow - overlapFrames; // 142

	explicit BasicPitch(juce::AudioFormatManager& formatManager);
	~BasicPitch() override;

	/** Starts transcribing `file` in the background (cancels any running pass). */
	void loadFile(const juce::File& file);
	void clear();

	Status getStatus() const { return status.load(std::memory_order_acquire); }
	float getProgress() const { return progress.load(std::memory_order_relaxed); }
	/** Why it is unavailable/failed (empty otherwise). */
	juce::String getErrorMessage() const;

	/** Key activations (index 0 = MIDI 21) at `timeSeconds`, linearly interpolated between frames.
	    Returns false unless the pass is ready. */
	bool getActivations(double timeSeconds, float* out88) const;

	/** Pure helpers (testable): frame index <-> time, exact per window (no drift). */
	static double frameToSeconds(int frame);
	static double secondsToFrame(double seconds);

private:
	void run() override;
	bool ensureRuntime(juce::String& error);
	/** Streams the file through the model window by window (constant memory). */
	bool infer(const juce::File& file, std::vector<std::uint8_t>& result, int& frames, juce::String& error);
	void fail(Status newStatus, const juce::String& message);

	struct Runtime; // ONNX Runtime handles (kept out of this header)
	std::unique_ptr<Runtime> runtime;

	juce::AudioFormatManager& formatManager;
	juce::File pendingFile;
	std::vector<std::uint8_t> posteriorgram; // numFrames * 88, activation * 255
	int numFrames = 0;

	std::atomic<Status> status { Status::idle };
	std::atomic<float> progress { 0.0f };
	juce::String errorMessage;
	mutable juce::CriticalSection errorLock;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BasicPitch)
};
