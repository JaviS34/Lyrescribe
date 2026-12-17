#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "Playback/AppController.h"
#include "State/AppState.h"

#include <array>

/**
 * Every note-detection parameter as a live control, for finding what works best on real music.
 * Picking a preset loads its values; touching any analysis value turns the preset into "Custom".
 * Meant for experimenting - the final app will likely keep only the presets.
 */
class NoteDetectionComponent : public juce::Component, private juce::Value::Listener, private juce::ChangeListener {
public:
	NoteDetectionComponent(AppState& state, AppController& controller) : appState(state), appController(controller) {
		auto names = NoteAnalysisSettings::getPresetNames();
		juce::Array<juce::var> presetValues;
		for (int i = 0; i < names.size(); ++i) presetValues.add(i);

		panel.addSection("Material", {
			new juce::ChoicePropertyComponent(preset, "Preset", names, presetValues),
		});
		panel.addSection("Analysis", {
			new juce::ChoicePropertyComponent(fftOrder, "Window", { "4096 (fast, coarse low end)", "8192", "16384 (precise, smeared)" }, { 12, 13, 14 }),
			new juce::SliderPropertyComponent(lowestNote, "Lowest note (MIDI)", 21, 108, 1),
			new juce::SliderPropertyComponent(highestNote, "Highest note (MIDI)", 21, 108, 1),
			new juce::SliderPropertyComponent(numHarmonics, "Harmonics summed", 1, 16, 1),
			new juce::SliderPropertyComponent(harmonicRolloff, "Harmonic rolloff", 0.3, 1.0, 0.01),
			new juce::SliderPropertyComponent(inharmonicity, "Inharmonicity (x1e-4)", 0.0, 20.0, 0.1),
			new juce::SliderPropertyComponent(whitening, "Spectral whitening", 0.0, 1.0, 0.01),
			new juce::SliderPropertyComponent(maxNotes, "Max notes", 1, 12, 1),
			new juce::SliderPropertyComponent(threshold, "Threshold (vs strongest)", 0.05, 0.95, 0.01),
			new juce::SliderPropertyComponent(noiseFloorDb, "Noise floor (dBFS)", -90.0, -20.0, 1.0),
			new juce::BooleanPropertyComponent(octaveCorrection, "Octave correction", "Prefer lower octave"),
			new juce::BooleanPropertyComponent(validateNotes, "Validate notes", "Drop octave ghosts"),
			new juce::BooleanPropertyComponent(klapuriWeighting, "Harmonic weighting", "Klapuri (favour low f0)"),
		});
		panel.addSection("Display", {
			new juce::ChoicePropertyComponent(stripShowsSalience, "Light strip shows", { "Note match", "Raw energy" }, { true, false }),
			new juce::SliderPropertyComponent(stripContrast, "Strip contrast", 0.3, 4.0, 0.05),
			new juce::SliderPropertyComponent(attackMs, "Fade in (ms)", 1.0, 500.0, 1.0, 0.5),
			new juce::SliderPropertyComponent(releaseMs, "Fade out (ms)", 10.0, 2000.0, 1.0, 0.5),
			new juce::BooleanPropertyComponent(showSpectrumLine, "Spectrum line", "Show above the strip"),
		});
		panel.addSection("Neural (Basic Pitch)", {
			new juce::SliderPropertyComponent(neuralThreshold, "Note threshold", 0.1, 0.9, 0.01),
		});
		addAndMakeVisible(panel);

		for (auto* v : allValues()) v->addListener(this);
		loadFromController();
		appState.addChangeListener(this);
		setSize(440, 690);
	}

	~NoteDetectionComponent() override {
		appState.removeChangeListener(this);
	}

	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff1e1e1e)); }
	void resized() override { panel.setBounds(getLocalBounds().reduced(4)); }

private:
	std::array<juce::Value*, 20> allValues() {
		return { &preset, &fftOrder, &lowestNote, &highestNote, &numHarmonics, &harmonicRolloff, &inharmonicity,
		         &whitening, &maxNotes, &threshold, &noiseFloorDb, &octaveCorrection, &validateNotes, &klapuriWeighting, &stripShowsSalience,
		         &stripContrast, &attackMs, &releaseMs, &showSpectrumLine, &neuralThreshold };
	}

	void loadFromController() {
		const juce::ScopedValueSetter<bool> guard(updating, true);
		const auto s = appController.getNoteAnalysisSettings();
		preset = static_cast<int>(appController.getNotePreset());
		fftOrder = s.fftOrder;
		lowestNote = s.lowestNote;
		highestNote = s.highestNote;
		numHarmonics = s.numHarmonics;
		harmonicRolloff = s.harmonicRolloff;
		inharmonicity = s.inharmonicity * 10000.0f;
		whitening = s.whitening;
		maxNotes = s.maxNotes;
		threshold = s.threshold;
		noiseFloorDb = s.noiseFloorDb;
		octaveCorrection = s.octaveCorrection;
		validateNotes = s.validateNotes;
		klapuriWeighting = s.klapuriWeighting;
		stripShowsSalience = s.stripShowsSalience;
		stripContrast = s.stripContrast;
		attackMs = s.attackMs;
		releaseMs = s.releaseMs;
		showSpectrumLine = s.showSpectrumLine;
		neuralThreshold = s.neuralThreshold;
	}

	NoteAnalysisSettings collect() const {
		NoteAnalysisSettings s;
		s.fftOrder = fftOrder.getValue();
		s.lowestNote = lowestNote.getValue();
		s.highestNote = highestNote.getValue();
		s.numHarmonics = numHarmonics.getValue();
		s.harmonicRolloff = static_cast<float>(static_cast<double>(harmonicRolloff.getValue()));
		s.inharmonicity = static_cast<float>(static_cast<double>(inharmonicity.getValue()) / 10000.0);
		s.whitening = static_cast<float>(static_cast<double>(whitening.getValue()));
		s.maxNotes = maxNotes.getValue();
		s.threshold = static_cast<float>(static_cast<double>(threshold.getValue()));
		s.noiseFloorDb = static_cast<float>(static_cast<double>(noiseFloorDb.getValue()));
		s.octaveCorrection = octaveCorrection.getValue();
		s.validateNotes = validateNotes.getValue();
		s.klapuriWeighting = klapuriWeighting.getValue();
		s.stripShowsSalience = stripShowsSalience.getValue();
		s.stripContrast = static_cast<float>(static_cast<double>(stripContrast.getValue()));
		s.attackMs = static_cast<float>(static_cast<double>(attackMs.getValue()));
		s.releaseMs = static_cast<float>(static_cast<double>(releaseMs.getValue()));
		s.showSpectrumLine = showSpectrumLine.getValue();
		s.neuralThreshold = static_cast<float>(static_cast<double>(neuralThreshold.getValue()));
		return s;
	}

	void valueChanged(juce::Value& v) override {
		if (updating) return;
		if (v.refersToSameSourceAs(preset)) {
			const int p = preset.getValue();
			if (p != static_cast<int>(NotePreset::custom))
				appController.setNotePreset(static_cast<NotePreset>(p));
		} else {
			appController.setNoteAnalysisSettings(collect());
		}
		loadFromController(); // reflect the preset (or "Custom") and any preset values
	}

	// Preset picked on the piano panel, etc.
	void changeListenerCallback(juce::ChangeBroadcaster*) override {
		if (!updating && static_cast<int>(preset.getValue()) != static_cast<int>(appController.getNotePreset()))
			loadFromController();
	}

	AppState& appState;
	AppController& appController;
	juce::PropertyPanel panel;
	bool updating = false;
	juce::Value preset, fftOrder, lowestNote, highestNote, numHarmonics, harmonicRolloff, inharmonicity, whitening,
	            maxNotes, threshold, noiseFloorDb, octaveCorrection, validateNotes, klapuriWeighting, stripShowsSalience, stripContrast, attackMs,
	            releaseMs, showSpectrumLine, neuralThreshold;
};

class NoteDetectionWindow : public juce::DocumentWindow {
public:
	NoteDetectionWindow(AppState& state, AppController& controller)
		: DocumentWindow("Note Detection", juce::Colour(0xff1e1e1e), DocumentWindow::closeButton) {
		setUsingNativeTitleBar(true);
		setResizable(true, false);
		setContentOwned(new NoteDetectionComponent(state, controller), true);
		centreWithSize(getWidth(), getHeight());
		setVisible(true);
	}

	void closeButtonPressed() override { setVisible(false); }
};
