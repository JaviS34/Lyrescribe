#pragma once
#include "Audio/BasicPitch.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

/**
 * What kind of material is being analysed. Each preset is a starting point for
 * NoteAnalysisSettings; changing any parameter by hand makes the settings "custom".
 */
enum class NotePreset {
	fullMix = 0, // a whole band/song: wide range, moderate polyphony
	piano,       // piano: wide range, stretched (inharmonic) partials, high polyphony
	guitar,      // guitar: E2..E6, bright harmonics
	bass,        // bass lines: low range, long window for frequency resolution
	voice,       // voice/choir: weak fundamentals, few notes
	custom,
};

/** Every tunable of the detector (and of how the keyboard animates it). */
struct NoteAnalysisSettings {
	//==== Analysis ====
	int fftOrder = 13;              // window = 2^order samples (13 = 8192, ~186 ms at 44.1 kHz)
	int lowestNote = 28;            // MIDI (28 = E1)
	int highestNote = 96;           // MIDI (96 = C7)
	int numHarmonics = 8;           // partials summed per candidate note
	float harmonicRolloff = 1.0f;   // weight of partial h = rolloff^(h-1) (multiplies the Klapuri weight if on)
	bool klapuriWeighting = true;   // weight partials by (f0 + 52) / (h*f0 + 320): favours real low fundamentals
	float inharmonicity = 0.0f;     // B in f_h = h*f0*sqrt(1 + B*h^2); ~0.0004 for piano
	float whitening = 0.5f;         // 0 = raw magnitudes, 1 = fully flattened spectral envelope
	int maxNotes = 6;               // detected notes per frame (caps how much of the keyboard lights)
	float threshold = 0.3f;         // a note must reach this fraction of the strongest note's salience
	float noiseFloorDb = -55.0f;    // windows quieter than this (RMS, dBFS) detect nothing
	bool octaveCorrection = true;   // prefer the lower octave when its odd partials are present
	bool validateNotes = true;      // drop notes made entirely of other notes' partials (octave ghosts)

	//==== Display (keyboard) ====
	bool stripShowsSalience = true; // light strip: note-match salience (true) or raw energy per semitone
	float stripContrast = 1.6f;     // gamma applied to the strip (higher = only strong matches glow)
	float attackMs = 60.0f;         // fade-in time constant for lit keys
	float releaseMs = 380.0f;       // fade-out time constant
	bool showSpectrumLine = false;  // also draw the spectrum curve above the strip
	float neuralThreshold = 0.5f;   // Basic Pitch activation at which a key counts as played

	static NoteAnalysisSettings forPreset(NotePreset preset);
	static juce::StringArray getPresetNames(); // index = NotePreset value
	/** Same detection parameters (ignores the display-only fields). */
	bool analysisEquals(const NoteAnalysisSettings& other) const;
};

/** One analysis result: what sounds around a moment of the file. */
struct NoteAnalysisFrame {
	static constexpr int numNotes = 128;
	static constexpr int spectrumBinsPerNote = 4; // spectrum line resolution: quarter-semitones

	double timeSeconds = -1.0;                 // centre of the analysed window; < 0 = nothing analysed
	std::array<float, numNotes> strength {};   // 0..1 continuous match strength (light strip)
	std::array<float, numNotes> level {};      // 0..1 how strongly each *detected* note sounds (0 = not detected)
	std::array<float, numNotes> centsOffset {}; // tuning of detected notes vs equal temperament (A = 440)
	std::array<float, numNotes * spectrumBinsPerNote> spectrum {}; // 0..1 log-frequency spectrum (dB scaled)

	bool isDetected(int note) const { return note >= 0 && note < numNotes && level[(size_t) note] > 0.0f; }
};

/**
 * Polyphonic note detection from short-time spectra - no machine learning, so it works offline,
 * instantly and on any material, at the cost of accuracy on dense mixes.
 *
 * Algorithm (after Klapuri, "Multiple fundamental frequency estimation by summing harmonic
 * amplitudes", ISMIR 2006): Hann-windowed FFT -> partial spectral whitening -> for every candidate
 * note, a weighted sum of the spectral peaks at its harmonic positions ("salience") -> pick the most
 * salient note, cancel its partials from the spectrum (only up to a smoothed harmonic envelope, so a
 * note that shares partials with it survives), repeat until `maxNotes` or the threshold. An octave
 * check prefers the lower octave when only the upper one's partials can't explain the spectrum.
 *
 * Threading: analyse() is a pure function (used by tests). The object itself owns a background
 * thread with its own AudioFormatReader; the UI calls requestAnalysis(time) each frame and reads
 * the latest result with getLatestFrame(). loadFile()/clear()/settings calls: message thread.
 */
class NoteAnalyzer {
public:
	explicit NoteAnalyzer(juce::AudioFormatManager& formatManagerIn);
	~NoteAnalyzer();

	bool loadFile(const juce::File& file);
	void clear();

	/** Asks for the window centred at `timeSeconds` to be analysed (latest request wins).
	    `precise` (use while paused) analyses a 4x longer window: sharper peaks, as Transcribe! does. */
	void requestAnalysis(double timeSeconds, bool precise = false);
	/** Copies the most recent result into `out`. Returns false if there is none yet. When the neural
	    pass is enabled and finished, its activations at the requested time replace the DSP notes
	    (the spectrum line and tuning stay DSP). */
	bool getLatestFrame(NoteAnalysisFrame& out) const;

	// Neural (Basic Pitch) whole-file pass, started by loadFile().
	/** Turning it on starts the pass for the loaded file if it hasn't run; off cancels a running pass
	    (a finished result is kept, so toggling back is instant). Message thread. */
	void setNeuralEnabled(bool enabled);
	bool isNeuralEnabled() const { return neuralEnabled.load(std::memory_order_relaxed); }
	BasicPitch::Status getNeuralStatus() const { return neural.getStatus(); }
	float getNeuralProgress() const { return neural.getProgress(); }
	juce::String getNeuralError() const { return neural.getErrorMessage(); }
	/** True when the keys currently come from the neural pass. */
	bool isUsingNeural() const { return isNeuralEnabled() && neural.getStatus() == BasicPitch::Status::ready; }

	NoteAnalysisSettings getSettings() const;
	void setSettings(const NoteAnalysisSettings& newSettings);
	NotePreset getPreset() const { return preset; }
	void setPreset(NotePreset newPreset);
	/** Settings changed by hand: keeps them and marks the preset as custom. */
	void setCustomSettings(const NoteAnalysisSettings& newSettings);

	/** Analyses `numSamples` of mono audio (length must be 2^settings.fftOrder). Pure; any thread. */
	static void analyse(const float* monoSamples, int numSamples, double sampleRate,
	                    const NoteAnalysisSettings& settings, NoteAnalysisFrame& out);

	static double noteToHz(double note) { return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); }
	static double hzToNote(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }

private:
	class Worker;
	void publish(const NoteAnalysisFrame& frame);
	juce::AudioFormatManager& formatManager;
	std::unique_ptr<Worker> worker;
	BasicPitch neural;
	std::atomic<bool> neuralEnabled { true };
	std::atomic<double> lastRequestedTime { -1.0 };
	juce::File loadedFile;

	mutable juce::SpinLock settingsLock;
	NoteAnalysisSettings settings;
	NotePreset preset = NotePreset::fullMix;

	mutable juce::SpinLock frameLock;
	NoteAnalysisFrame latestFrame;
	bool hasFrame = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoteAnalyzer)
};
