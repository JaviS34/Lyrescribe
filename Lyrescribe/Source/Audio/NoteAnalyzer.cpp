#include "Audio/NoteAnalyzer.h"

#include <optional>

#include <algorithm>
#include <cmath>
#include <numeric>

//==============================Settings / presets===================================
NoteAnalysisSettings NoteAnalysisSettings::forPreset(NotePreset preset) {
	NoteAnalysisSettings s; // defaults = full mix
	switch (preset) {
		case NotePreset::fullMix:
		case NotePreset::custom:
			break;
		case NotePreset::piano:
			s.lowestNote = 21; s.highestNote = 108;   // the whole keyboard
			s.numHarmonics = 10;
			s.inharmonicity = 0.0004f;               // stretched partials of real strings
			s.maxNotes = 8; s.threshold = 0.25f;
			break;
		case NotePreset::guitar:
			s.lowestNote = 40; s.highestNote = 88;   // E2 .. E6
			s.numHarmonics = 10;
			s.inharmonicity = 0.0001f;
			s.maxNotes = 6; s.threshold = 0.3f;
			break;
		case NotePreset::bass:
			s.fftOrder = 14;                          // longer window: low notes are close in Hz
			s.lowestNote = 23; s.highestNote = 55;   // B0 .. G3: follow the bass line, not the chords
			s.numHarmonics = 6; s.harmonicRolloff = 0.9f;
			s.maxNotes = 2; s.threshold = 0.4f;
			s.octaveCorrection = true;
			break;
		case NotePreset::voice:
			s.lowestNote = 36; s.highestNote = 84;   // C2 .. C6
			s.numHarmonics = 12; // formants: upper partials matter
			s.maxNotes = 4; s.threshold = 0.35f;
			s.octaveCorrection = true;               // voices often have weak fundamentals
			break;
	}
	return s;
}

juce::StringArray NoteAnalysisSettings::getPresetNames() {
	return { "Full Mix", "Piano", "Guitar", "Bass", "Voice / Choir", "Custom" };
}

bool NoteAnalysisSettings::analysisEquals(const NoteAnalysisSettings& o) const {
	return fftOrder == o.fftOrder && lowestNote == o.lowestNote && highestNote == o.highestNote
	    && numHarmonics == o.numHarmonics && harmonicRolloff == o.harmonicRolloff
	    && inharmonicity == o.inharmonicity && whitening == o.whitening && maxNotes == o.maxNotes
	    && threshold == o.threshold && noiseFloorDb == o.noiseFloorDb
	    && octaveCorrection == o.octaveCorrection && validateNotes == o.validateNotes
	    && klapuriWeighting == o.klapuriWeighting;
}

//==============================Pure analysis=========================================
namespace {
	struct Spectrum {
		const float* data = nullptr;
		int numBins = 0;
		double binHz = 1.0;
	};

	struct Peak {
		float value = 0.0f;
		int bin = -1;
	};

	/** Largest value within +-tolSemitones of `hz` (always at least the nearest bin). */
	Peak findPeak(const Spectrum& s, double hz, double tolSemitones) {
		const double ratio = std::pow(2.0, tolSemitones / 12.0);
		const double centre = hz / s.binHz;
		int lo = static_cast<int>(std::floor(hz / ratio / s.binHz));
		int hi = static_cast<int>(std::ceil(hz * ratio / s.binHz));
		const int nearest = static_cast<int>(std::lround(centre));
		lo = juce::jlimit(1, s.numBins - 2, juce::jmin(lo, nearest));
		hi = juce::jlimit(1, s.numBins - 2, juce::jmax(hi, nearest));
		Peak p;
		for (int b = lo; b <= hi; ++b)
			if (s.data[b] > p.value) { p.value = s.data[b]; p.bin = b; }
		return p;
	}

	double partialHz(double f0, int h, float inharmonicity) {
		return h * f0 * std::sqrt(1.0 + inharmonicity * h * h);
	}

	float harmonicWeight(int h, double f0, const NoteAnalysisSettings& st) {
		const float rolloff = std::pow(st.harmonicRolloff, static_cast<float>(h - 1));
		if (!st.klapuriWeighting)
			return rolloff;
		// Klapuri 2006: g(f0, h) = (f0 + alpha) / (h*f0 + beta), normalised so h = 1 at 440 Hz ~ 1.
		constexpr double alpha = 52.0, beta = 320.0;
		const double g = (f0 + alpha) / (h * f0 + beta) / ((440.0 + alpha) / (440.0 + beta));
		return rolloff * static_cast<float>(g);
	}

	constexpr double partialToleranceSemitones = 0.5;

	float salience(const Spectrum& s, int note, const NoteAnalysisSettings& st, int firstHarmonic = 1, int step = 1) {
		const double f0 = NoteAnalyzer::noteToHz(note);
		const double nyquistHz = s.binHz * (s.numBins - 1);
		float sum = 0.0f;
		for (int h = firstHarmonic; h <= st.numHarmonics; h += step) {
			const double hz = partialHz(f0, h, st.inharmonicity);
			if (hz > nyquistHz * 0.95)
				break;
			sum += harmonicWeight(h, f0, st) * findPeak(s, hz, partialToleranceSemitones).value;
		}
		return sum;
	}

	float sumOfWeights(const NoteAnalysisSettings& st, double f0, int firstHarmonic, int step) {
		float w = 0.0f;
		for (int h = firstHarmonic; h <= st.numHarmonics; h += step)
			w += harmonicWeight(h, f0, st);
		return w;
	}

	/**
	 * Removes a detected note's partials from `residual`. Each partial is reduced by at most the
	 * smoothed harmonic envelope (mean of it and its neighbours), so a louder partial that belongs
	 * to another note too (e.g. C4's 3rd = G4's 2nd) keeps the excess for that note.
	 */
	void cancelPartials(std::vector<float>& residual, const Spectrum& s, int note, const NoteAnalysisSettings& st) {
		const double f0 = NoteAnalyzer::noteToHz(note);
		const double nyquistHz = s.binHz * (s.numBins - 1);
		std::vector<Peak> peaks;
		for (int h = 1; h <= st.numHarmonics; ++h) {
			const double hz = partialHz(f0, h, st.inharmonicity);
			if (hz > nyquistHz * 0.95)
				break;
			peaks.push_back(findPeak(s, hz, partialToleranceSemitones));
		}
		const int n = static_cast<int>(peaks.size());
		for (int i = 0; i < n; ++i) {
			if (peaks[(size_t) i].bin < 0 || peaks[(size_t) i].value <= 0.0f)
				continue;
			float envelope = 0.0f;
			int count = 0;
			for (int j = juce::jmax(0, i - 1); j <= juce::jmin(n - 1, i + 1); ++j) { envelope += peaks[(size_t) j].value; ++count; }
			envelope /= static_cast<float>(count);
			const float removeFraction = juce::jmin(1.0f, envelope / peaks[(size_t) i].value) * 0.95f;
			// The Hann main lobe is 4 bins wide: clear the whole lobe around the peak.
			for (int b = juce::jmax(0, peaks[(size_t) i].bin - 2); b <= juce::jmin(s.numBins - 1, peaks[(size_t) i].bin + 2); ++b)
				residual[(size_t) b] *= (1.0f - removeFraction);
		}
	}

	/** Fine tuning of a detected note in cents, from a parabolic fit on its strongest low partial. */
	float estimateCents(const std::vector<float>& magnitude, double binHz, int numBins, int note, const NoteAnalysisSettings& st) {
		const Spectrum raw { magnitude.data(), numBins, binHz };
		const double f0 = NoteAnalyzer::noteToHz(note);
		Peak best; int bestH = 1;
		for (int h = 1; h <= juce::jmin(3, st.numHarmonics); ++h) {
			const auto p = findPeak(raw, partialHz(f0, h, st.inharmonicity), partialToleranceSemitones);
			// Prefer the fundamental unless an upper partial is clearly stronger.
			if (p.value > best.value * (h == 1 ? 1.0f : 1.5f)) { best = p; bestH = h; }
		}
		if (best.bin < 1 || best.bin >= numBins - 1)
			return 0.0f;
		const auto lnAt = [&](int b) { return std::log(juce::jmax(1.0e-9f, magnitude[(size_t) b])); };
		const float a = lnAt(best.bin - 1), b = lnAt(best.bin), c = lnAt(best.bin + 1);
		const float denom = a - 2.0f * b + c;
		const float delta = std::abs(denom) > 1.0e-9f ? juce::jlimit(-0.5f, 0.5f, 0.5f * (a - c) / denom) : 0.0f;
		const double hz = (best.bin + delta) * binHz / (bestH * std::sqrt(1.0 + st.inharmonicity * bestH * bestH));
		return juce::jlimit(-50.0f, 50.0f, static_cast<float>(100.0 * (NoteAnalyzer::hzToNote(hz) - note)));
	}
}

void NoteAnalyzer::analyse(const float* mono, int numSamples, double sampleRate,
                           const NoteAnalysisSettings& st, NoteAnalysisFrame& out) {
	const double time = out.timeSeconds;
	out = NoteAnalysisFrame {};
	out.timeSeconds = time;

	const int order = juce::jlimit(10, 15, st.fftOrder);
	const int n = 1 << order;
	if (numSamples != n || sampleRate <= 0.0)
		return;

	// Loudness gate (soft over 6 dB above the floor so notes fade rather than pop).
	double sumSquares = 0.0;
	for (int i = 0; i < n; ++i) sumSquares += static_cast<double>(mono[i]) * mono[i];
	const float rmsDb = juce::Decibels::gainToDecibels(static_cast<float>(std::sqrt(sumSquares / n)), -120.0f);
	const float gate = juce::jlimit(0.0f, 1.0f, (rmsDb - st.noiseFloorDb) / 6.0f);

	// FFT (cached per thread and order: construction does the twiddle setup).
	thread_local std::unique_ptr<juce::dsp::FFT> fft;
	if (fft == nullptr || fft->getSize() != n)
		fft = std::make_unique<juce::dsp::FFT>(order);
	thread_local std::vector<float> fftData;
	fftData.assign(static_cast<size_t>(2 * n), 0.0f);
	for (int i = 0; i < n; ++i) {
		const float hann = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(n));
		fftData[(size_t) i] = mono[i] * hann;
	}
	fft->performFrequencyOnlyForwardTransform(fftData.data(), true);

	const int numBins = n / 2 + 1;
	const double binHz = sampleRate / n;
	// Scale so a full-scale sine reads ~1.0 (Hann coherent gain is 0.5).
	std::vector<float> magnitude(static_cast<size_t>(numBins));
	for (int k = 0; k < numBins; ++k)
		magnitude[(size_t) k] = fftData[(size_t) k] * 4.0f / static_cast<float>(n);

	// Spectrum line (fallback display): dB over -80..0 at quarter-semitone resolution.
	{
		const Spectrum raw { magnitude.data(), numBins, binHz };
		for (size_t i = 0; i < out.spectrum.size(); ++i) {
			const double note = static_cast<double>(i) / NoteAnalysisFrame::spectrumBinsPerNote;
			const double hz = noteToHz(note);
			if (hz >= binHz * (numBins - 2)) break;
			const float v = findPeak(raw, hz, 0.5 / NoteAnalysisFrame::spectrumBinsPerNote).value;
			out.spectrum[i] = gate * juce::jlimit(0.0f, 1.0f, (juce::Decibels::gainToDecibels(v, -100.0f) + 80.0f) / 80.0f);
		}
	}
	if (gate <= 0.0f)
		return;

	// Partial whitening: divide by the local (1/3-octave) mean raised to `whitening`. This evens out
	// the spectral tilt so bright and dark notes compete fairly. Prefix sums keep it O(bins).
	std::vector<double> prefix(static_cast<size_t>(numBins + 1), 0.0);
	for (int k = 0; k < numBins; ++k) prefix[(size_t) k + 1] = prefix[(size_t) k] + magnitude[(size_t) k];
	const double globalMean = prefix.back() / numBins;
	std::vector<float> white(static_cast<size_t>(numBins));
	for (int k = 0; k < numBins; ++k) {
		// +-1/6 octave, but never narrower than ~+-12 bins: a narrower window would contain little
		// more than the peak itself and flatten low fundamentals away (octave-up errors).
		const int half = juce::jmax(12, static_cast<int>(k * 0.12));
		const int lo = juce::jmax(0, k - half), hi = juce::jmin(numBins - 1, k + half);
		const double localMean = (prefix[(size_t) hi + 1] - prefix[(size_t) lo]) / (hi - lo + 1);
		const double envelope = juce::jmax(localMean, globalMean * 0.05, 1.0e-9);
		white[(size_t) k] = static_cast<float>(magnitude[(size_t) k] / std::pow(envelope, static_cast<double>(st.whitening)));
	}

	const int lowNote = juce::jlimit(0, 127, juce::jmin(st.lowestNote, st.highestNote));
	const int highNote = juce::jlimit(0, 127, juce::jmax(st.lowestNote, st.highestNote));
	const Spectrum original { white.data(), numBins, binHz };

	// Iterative estimation and cancellation.
	std::vector<float> residual = white;
	const Spectrum res { residual.data(), numBins, binHz };
	float firstSalience = 0.0f;

	for (int iteration = 0; iteration < juce::jlimit(0, 16, st.maxNotes); ++iteration) {
		int bestNote = -1;
		float bestSalience = 0.0f;
		for (int note = lowNote; note <= highNote; ++note) {
			if (out.level[(size_t) note] > 0.0f) continue;
			const float sal = salience(res, note, st);
			if (sal > bestSalience) { bestSalience = sal; bestNote = note; }
		}
		if (bestNote < 0) break;
		if (iteration == 0) firstSalience = bestSalience;
		if (firstSalience <= 0.0f || bestSalience < st.threshold * firstSalience) break;

		// Octave check: if the octave below has its odd partials (which the chosen note can't
		// explain) at a comparable average strength, the true pitch is the lower one.
		if (st.octaveCorrection && bestNote - 12 >= lowNote && out.level[(size_t) bestNote - 12] <= 0.0f) {
			const double f0 = noteToHz(bestNote);
			const float oddAverage = salience(res, bestNote - 12, st, 1, 2) / sumOfWeights(st, f0 * 0.5, 1, 2);
			const float average = bestSalience / sumOfWeights(st, f0, 1, 1);
			if (oddAverage > 0.5f * average) {
				bestNote -= 12;
				bestSalience = juce::jmax(bestSalience, salience(res, bestNote, st));
			}
		}

		out.level[(size_t) bestNote] = gate * juce::jlimit(0.05f, 1.0f, bestSalience / firstSalience);
		out.centsOffset[(size_t) bestNote] = estimateCents(magnitude, binHz, numBins, bestNote, st);
		cancelPartials(residual, original, bestNote, st);
	}

	// Validation: a note must still explain something once every *other* detected note is cancelled.
	// This removes ghosts made entirely of other notes' partials (typically the octave above a bass
	// note, whose partials are all even partials of the bass).
	if (st.validateNotes && firstSalience > 0.0f) {
		std::vector<int> detected;
		for (int note = lowNote; note <= highNote; ++note)
			if (out.level[(size_t) note] > 0.0f) detected.push_back(note);
		if (detected.size() > 1) {
			std::vector<int> ghosts;
			for (int note : detected) {
				std::vector<float> others = white;
				for (int other : detected)
					if (other != note) cancelPartials(others, original, other, st);
				const Spectrum rest { others.data(), numBins, binHz };
				if (salience(rest, note, st) < st.threshold * firstSalience * 0.6f)
					ghosts.push_back(note);
			}
			// Never remove everything: if all look redundant, keep the strongest.
			if (ghosts.size() < detected.size())
				for (int note : ghosts) { out.level[(size_t) note] = 0.0f; out.centsOffset[(size_t) note] = 0.0f; }
		}
	}

	// Light strip: detected notes at their level, plus the evidence left unexplained (near misses);
	// or the raw whitened energy per semitone.
	float maxValue = 1.0e-9f;
	std::array<float, NoteAnalysisFrame::numNotes> raw {};
	for (int note = lowNote; note <= highNote; ++note) {
		if (st.stripShowsSalience) {
			raw[(size_t) note] = firstSalience > 0.0f ? salience(res, note, st) / firstSalience : 0.0f;
			maxValue = 1.0f;
		} else {
			raw[(size_t) note] = findPeak(original, noteToHz(note), 0.5).value;
			maxValue = juce::jmax(maxValue, raw[(size_t) note]);
		}
	}
	const float contrast = juce::jmax(0.1f, st.stripContrast);
	for (int note = lowNote; note <= highNote; ++note) {
		const float value = juce::jlimit(0.0f, 1.0f, raw[(size_t) note] / maxValue);
		out.strength[(size_t) note] = juce::jmax(out.level[(size_t) note], gate * std::pow(value, contrast));
	}
}

//==============================Background worker=====================================
class NoteAnalyzer::Worker : public juce::Thread {
public:
	Worker(NoteAnalyzer& ownerIn, std::unique_ptr<juce::AudioFormatReader> readerIn)
		: juce::Thread("Lyrescribe note analysis"), owner(ownerIn), reader(std::move(readerIn)) {}

	~Worker() override { stopThread(2000); }

	void request(double timeSeconds, bool isPrecise) {
		requestedTime.store(timeSeconds, std::memory_order_relaxed);
		precise.store(isPrecise, std::memory_order_relaxed);
		notify();
	}

	void settingsChanged() {
		settingsVersion.fetch_add(1, std::memory_order_relaxed);
		notify();
	}

	void run() override {
		double lastTime = -1.0;
		int lastVersion = -1;
		bool lastPrecise = false;
		while (!threadShouldExit()) {
			const double time = requestedTime.load(std::memory_order_relaxed);
			const int version = settingsVersion.load(std::memory_order_relaxed);
			const bool isPrecise = precise.load(std::memory_order_relaxed);
			if (time < 0.0 || (time == lastTime && version == lastVersion && isPrecise == lastPrecise)) {
				wait(-1); // notify() from request()/settingsChanged() wakes us
				continue;
			}
			lastTime = time;
			lastVersion = version;
			lastPrecise = isPrecise;

			const auto st = owner.getSettings();

			// Paused + spectrum shown: draw the spectrum from a 4x longer window (~0.75 s at 44.1 kHz, like
			// Transcribe!'s up-to-1 s DFT), so notes are sharp, separate spikes. Detection keeps its own
			// window: measured on the test set, longer windows did not detect notes more reliably.
			std::optional<NoteAnalysisFrame> preciseSpectrum;
			if (isPrecise && st.showSpectrumLine && st.fftOrder < 15) {
				auto longSettings = st;
				longSettings.fftOrder = juce::jmin(15, st.fftOrder + 2);
				const int longN = 1 << longSettings.fftOrder;
				fetchWindow(static_cast<juce::int64>(time * reader->sampleRate) - longN / 2, longN);
				preciseSpectrum.emplace();
				NoteAnalyzer::analyse(window.data(), longN, reader->sampleRate, longSettings, *preciseSpectrum);
			}
			const int n = 1 << juce::jlimit(10, 15, st.fftOrder);
			const auto centre = static_cast<juce::int64>(time * reader->sampleRate);
			fetchWindow(centre - n / 2, n);

			NoteAnalysisFrame frame;
			frame.timeSeconds = time;
			NoteAnalyzer::analyse(window.data(), n, reader->sampleRate, st, frame);
			if (preciseSpectrum)
				frame.spectrum = preciseSpectrum->spectrum;
			owner.publish(frame);
		}
	}

private:
	/**
	 * Fills `window` with mono samples [start, start + n). Consecutive windows overlap during
	 * playback, so only the new part is read - sequential reads keep compressed formats cheap.
	 */
	void fetchWindow(juce::int64 start, int n) {
		if (static_cast<int>(window.size()) != n) {
			window.assign(static_cast<size_t>(n), 0.0f);
			windowStart = std::numeric_limits<juce::int64>::min();
		}
		juce::int64 keepFrom = start;
		int kept = 0;
		if (windowStart != std::numeric_limits<juce::int64>::min() && start >= windowStart && start < windowStart + n) {
			kept = static_cast<int>(windowStart + n - start);
			std::memmove(window.data(), window.data() + (start - windowStart), sizeof(float) * static_cast<size_t>(kept));
			keepFrom = start + kept;
		}
		readMono(keepFrom, n - kept, window.data() + kept);
		windowStart = start;
	}

	void readMono(juce::int64 start, int count, float* dest) {
		if (count <= 0) return;
		const int channels = juce::jlimit(1, 8, static_cast<int>(reader->numChannels));
		scratch.setSize(channels, count, false, false, true);
		// read() zero-fills anything before 0 or past the end of the file.
		reader->read(&scratch, 0, count, start, true, true);
		juce::FloatVectorOperations::copy(dest, scratch.getReadPointer(0), count);
		for (int c = 1; c < channels; ++c)
			juce::FloatVectorOperations::add(dest, scratch.getReadPointer(c), count);
		if (channels > 1)
			juce::FloatVectorOperations::multiply(dest, 1.0f / static_cast<float>(channels), count);
	}

	NoteAnalyzer& owner;
	std::unique_ptr<juce::AudioFormatReader> reader;
	std::atomic<double> requestedTime { -1.0 };
	std::atomic<int> settingsVersion { 0 };
	std::atomic<bool> precise { false };
	std::vector<float> window;
	juce::int64 windowStart = std::numeric_limits<juce::int64>::min();
	juce::AudioBuffer<float> scratch;
};

//==============================NoteAnalyzer==========================================
NoteAnalyzer::NoteAnalyzer(juce::AudioFormatManager& formatManagerIn) : formatManager(formatManagerIn), neural(formatManagerIn) {}

NoteAnalyzer::~NoteAnalyzer() { clear(); }

bool NoteAnalyzer::loadFile(const juce::File& file) {
	clear();
	std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
	if (reader == nullptr || reader->sampleRate <= 0.0)
		return false;
	worker = std::make_unique<Worker>(*this, std::move(reader));
	worker->startThread(juce::Thread::Priority::low);
	loadedFile = file;
	if (isNeuralEnabled())
		neural.loadFile(file);
	return true;
}

void NoteAnalyzer::clear() {
	worker.reset(); // stops the thread and closes its reader
	neural.clear();
	loadedFile = juce::File {};
	lastRequestedTime.store(-1.0, std::memory_order_relaxed);
	const juce::SpinLock::ScopedLockType lock(frameLock);
	latestFrame = NoteAnalysisFrame {};
	hasFrame = false;
}

void NoteAnalyzer::setNeuralEnabled(bool enabled) {
	neuralEnabled.store(enabled, std::memory_order_relaxed);
	const auto status = neural.getStatus();
	if (enabled && loadedFile != juce::File {} && (status == BasicPitch::Status::idle || status == BasicPitch::Status::failed))
		neural.loadFile(loadedFile);
	else if (!enabled && status == BasicPitch::Status::running)
		neural.clear(); // don't spend CPU on something that won't be shown
}

void NoteAnalyzer::requestAnalysis(double timeSeconds, bool precise) {
	lastRequestedTime.store(juce::jmax(0.0, timeSeconds), std::memory_order_relaxed);
	if (worker != nullptr)
		worker->request(juce::jmax(0.0, timeSeconds), precise);
}

bool NoteAnalyzer::getLatestFrame(NoteAnalysisFrame& out) const {
	bool have = false;
	{
		const juce::SpinLock::ScopedLockType lock(frameLock);
		if (hasFrame) {
			out = latestFrame;
			have = true;
		}
	}
	if (!isUsingNeural())
		return have;

	// Neural keys: exact at the requested time (no analysis lag), straight from the posteriorgram.
	const double time = lastRequestedTime.load(std::memory_order_relaxed);
	std::array<float, BasicPitch::numKeys> activation {};
	if (time < 0.0 || !neural.getActivations(time, activation.data()))
		return have;
	if (!have)
		out = NoteAnalysisFrame {};
	const float threshold = getSettings().neuralThreshold;
	for (size_t note = 0; note < 128; ++note) {
		const int key = static_cast<int>(note) - BasicPitch::firstMidiNote;
		const float a = (key >= 0 && key < BasicPitch::numKeys) ? activation[static_cast<size_t>(key)] : 0.0f;
		const bool dspAgrees = out.level[note] > 0.0f;
		out.strength[note] = a;
		out.level[note] = a >= threshold ? a : 0.0f;
		if (!dspAgrees || out.level[note] <= 0.0f)
			out.centsOffset[note] = 0.0f; // tuning comes from the DSP peak only when both agree
	}
	out.timeSeconds = time;
	return true;
}

void NoteAnalyzer::publish(const NoteAnalysisFrame& frame) {
	const juce::SpinLock::ScopedLockType lock(frameLock);
	latestFrame = frame;
	hasFrame = true;
}

NoteAnalysisSettings NoteAnalyzer::getSettings() const {
	const juce::SpinLock::ScopedLockType lock(settingsLock);
	return settings;
}

void NoteAnalyzer::setSettings(const NoteAnalysisSettings& newSettings) {
	bool reanalyse = false;
	{
		const juce::SpinLock::ScopedLockType lock(settingsLock);
		// The strip values are computed by the analysis too.
		reanalyse = !settings.analysisEquals(newSettings) || settings.stripShowsSalience != newSettings.stripShowsSalience
		         || settings.stripContrast != newSettings.stripContrast;
		settings = newSettings;
	}
	if (reanalyse && worker != nullptr)
		worker->settingsChanged();
}

void NoteAnalyzer::setPreset(NotePreset newPreset) {
	preset = newPreset;
	if (newPreset == NotePreset::custom)
		return;
	// Presets change the analysis only; keep the user's display choices.
	auto s = NoteAnalysisSettings::forPreset(newPreset);
	const auto current = getSettings();
	s.stripShowsSalience = current.stripShowsSalience;
	s.stripContrast = current.stripContrast;
	s.attackMs = current.attackMs;
	s.releaseMs = current.releaseMs;
	s.showSpectrumLine = current.showSpectrumLine;
	setSettings(s);
}

void NoteAnalyzer::setCustomSettings(const NoteAnalysisSettings& newSettings) {
	const auto current = getSettings();
	if (!current.analysisEquals(newSettings))
		preset = NotePreset::custom;
	setSettings(newSettings);
}
