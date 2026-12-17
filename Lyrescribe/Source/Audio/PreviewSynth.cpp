#include "Audio/PreviewSynth.h"

#include <cmath>

namespace {
	struct SineSound final : juce::SynthesiserSound {
		bool appliesToNote(int) override { return true; }
		bool appliesToChannel(int) override { return true; }
	};

	/** Phase-continuous sine with an ADSR (attack, full sustain, release). */
	class SineVoice final : public juce::SynthesiserVoice {
	public:
		bool canPlaySound(juce::SynthesiserSound* sound) override { return dynamic_cast<SineSound*>(sound) != nullptr; }

		void setCurrentPlaybackSampleRate(double newRate) override {
			juce::SynthesiserVoice::setCurrentPlaybackSampleRate(newRate);
			if (newRate > 0.0) {
				envelope.setSampleRate(newRate);
				envelope.setParameters({ static_cast<float>(PreviewSynth::attackSeconds), 0.0f, 1.0f,
				                         static_cast<float>(PreviewSynth::releaseSeconds) });
			}
		}

		void startNote(int midiNoteNumber, float, juce::SynthesiserSound*, int) override {
			phase = 0.0; // the envelope starts from 0, so restarting the phase can't click
			phaseIncrement = juce::MathConstants<double>::twoPi
			               * juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber) / getSampleRate();
			envelope.reset();
			envelope.noteOn();
		}

		void stopNote(float, bool allowTailOff) override {
			if (allowTailOff) {
				envelope.noteOff();
			} else {
				// Only reached when a voice is stolen; with 16 voices that needs 16 held notes.
				envelope.reset();
				clearCurrentNote();
			}
		}

		void pitchWheelMoved(int) override {}
		void controllerMoved(int, int) override {}

		void renderNextBlock(juce::AudioBuffer<float>& output, int startSample, int numSamples) override {
			if (!isVoiceActive())
				return;
			for (int i = startSample; i < startSample + numSamples; ++i) {
				const float sample = static_cast<float>(std::sin(phase)) * envelope.getNextSample();
				phase += phaseIncrement;
				if (phase >= juce::MathConstants<double>::twoPi)
					phase -= juce::MathConstants<double>::twoPi;
				for (int c = 0; c < output.getNumChannels(); ++c)
					output.addSample(c, i, sample);
				if (!envelope.isActive()) {
					clearCurrentNote();
					break;
				}
			}
		}

	private:
		juce::ADSR envelope;
		double phase = 0.0, phaseIncrement = 0.0;
	};
}

PreviewSynth::PreviewSynth() {
	for (int i = 0; i < 16; ++i)
		synth.addVoice(new SineVoice());
	synth.addSound(new SineSound());
}

float PreviewSynth::volumeToGain(float volume01) {
	// Perceptual curve: 0 = silent, 0.5 = -18 dB, 1 = -6 dB (a sine at full scale is very loud).
	const float v = juce::jlimit(0.0f, 1.0f, volume01);
	if (v <= 0.0f) return 0.0f;
	return juce::Decibels::decibelsToGain(-6.0f - 24.0f * (1.0f - v));
}

void PreviewSynth::noteOn(int midiNote) {
	if (juce::isPositiveAndBelow(midiNote, 128) && !isNoteDown(midiNote))
		keyboardState.noteOn(midiChannel, midiNote, 1.0f);
}

void PreviewSynth::noteOff(int midiNote) {
	if (juce::isPositiveAndBelow(midiNote, 128) && isNoteDown(midiNote))
		keyboardState.noteOff(midiChannel, midiNote, 0.0f);
}

void PreviewSynth::allNotesOff() {
	keyboardState.allNotesOff(midiChannel);
}

void PreviewSynth::prepare(double sampleRate, int maxBlockSize) {
	synth.setCurrentPlaybackSampleRate(sampleRate);
	keyboardState.reset();
	scratch.setSize(1, juce::jmax(1, maxBlockSize));
	midi.ensureSize(1024);
	gain.reset(sampleRate, 0.05);
	gain.setCurrentAndTargetValue(targetGain.load(std::memory_order_relaxed));
}

bool PreviewSynth::renderAdding(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) {
	// Render in scratch-sized chunks so a larger-than-expected block can't make us allocate.
	bool sounding = false;
	gain.setTargetValue(targetGain.load(std::memory_order_relaxed));
	int done = 0;
	while (done < numSamples) {
		const int chunk = juce::jmin(numSamples - done, scratch.getNumSamples());
		midi.clear();
		keyboardState.processNextMidiBuffer(midi, 0, chunk, true);
		scratch.clear(0, 0, chunk);
		synth.renderNextBlock(scratch, midi, 0, chunk);

		for (int i = 0; i < chunk; ++i) {
			const float sample = scratch.getSample(0, i) * gain.getNextValue();
			for (int c = 0; c < buffer.getNumChannels(); ++c)
				buffer.addSample(c, startSample + done + i, sample);
		}
		done += chunk;
	}
	for (int v = 0; v < synth.getNumVoices(); ++v)
		if (synth.getVoice(v)->isVoiceActive()) { sounding = true; break; }
	return sounding;
}
