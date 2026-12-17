#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "UI/PianoKeyboard.h"

#include <functional>

/**
 * The toggleable bottom panel: a rounded box styled like the waveform, with a compact column of
 * controls on the left (what kind of material to listen for, the neural-detection pill, the preview
 * tone's volume, the spectrum-line toggle, a shortcut to the detection settings) and the keyboard
 * filling the rest.
 */
class PianoPanel : public juce::Component, private juce::ChangeListener, private juce::Timer {
public:
	PianoPanel(AppState& state, AppController& controller);
	~PianoPanel() override;

	std::function<void()> onOpenDetectionSettings;

	PianoKeyboard& getKeyboard() { return keyboard; }

	void paint(juce::Graphics& g) override;
	void resized() override;

private:
	void changeListenerCallback(juce::ChangeBroadcaster*) override;
	void timerCallback() override; // neural progress / status (4 Hz, cheap)
	void updateNeuralPill();
	void syncFromState();
	void styleControls();

	AppState& appState;
	AppController& appController;
	ThemeSettings themeSettings;

	juce::Label presetLabel { {}, "Listen for" };
	juce::ComboBox presetBox;
	juce::Label toneLabel { {}, "Tone volume" };
	juce::Slider toneSlider { juce::Slider::LinearBar, juce::Slider::NoTextBox };
	juce::TextButton tuneButton { "Tune..." };
	juce::TextButton spectrumButton { "Spectrum" };
	juce::TextButton neuralButton { "AI" };
	PianoKeyboard keyboard;

	juce::Rectangle<float> box;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoPanel)
};
