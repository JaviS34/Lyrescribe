#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

/**
 * The tone played when a piano key is clicked: a pure sine with a short attack/release envelope,
 * so notes start and stop without clicks (including retriggers and fast glissandos).
 *
 * The UI presses keys through noteOn()/noteOff() (message thread), which go into a
 * juce::MidiKeyboardState - JUCE's standard thread-safe bridge from a keyboard UI to a synth. The
 * audio thread turns them into MIDI and renders a juce::Synthesiser with sine voices.
 */
class PreviewSynth {
public:
	PreviewSynth();

	//==== Message thread ====
	void noteOn(int midiNote);
	void noteOff(int midiNote);
	void allNotesOff();
	bool isNoteDown(int midiNote) const { return keyboardState.isNoteOn(midiChannel, midiNote); }
	/** 0..1 slider position; mapped to gain on a curve (half = -18 dB, full = -6 dB). */
	void setVolume(float volume01) { targetGain.store(volumeToGain(volume01), std::memory_order_relaxed); }
	static float volumeToGain(float volume01);

	//==== Audio thread ====
	void prepare(double sampleRate, int maxBlockSize);
	/** Adds the preview tone to `buffer` (all channels). Returns true if any voice is sounding. */
	bool renderAdding(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

	static constexpr int midiChannel = 1;
	static constexpr double attackSeconds = 0.012;
	static constexpr double releaseSeconds = 0.18;

private:
	juce::MidiKeyboardState keyboardState;
	juce::Synthesiser synth;
	juce::MidiBuffer midi;
	juce::AudioBuffer<float> scratch;
	juce::SmoothedValue<float> gain;
	std::atomic<float> targetGain { volumeToGain(0.5f) };

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PreviewSynth)
};
