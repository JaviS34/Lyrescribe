#include "UI/PianoPanel.h"
#include "GLOBAL_CONSTANTS.h"

PianoPanel::PianoPanel(AppState& state, AppController& controller)
	: appState(state), appController(controller), themeSettings(state.getThemeSettings()), keyboard(state, controller) {
	themeSettings.onChange = [this] { styleControls(); repaint(); };
	setWantsKeyboardFocus(false);

	presetBox.addItemList(NoteAnalysisSettings::getPresetNames(), 1); // item id = NotePreset + 1
	presetBox.setItemEnabled(static_cast<int>(NotePreset::custom) + 1, false); // reached by tuning, not chosen
	presetBox.setTooltip("What kind of material to listen for. Tunes the note detection.");
	presetBox.onChange = [this] {
		const int id = presetBox.getSelectedId();
		if (id > 0 && id - 1 != static_cast<int>(NotePreset::custom))
			appController.setNotePreset(static_cast<NotePreset>(id - 1));
	};

	toneSlider.setRange(0.0, 1.0, 0.01);
	toneSlider.setTooltip("Volume of the tone played when you click a key");
	toneSlider.setTextValueSuffix("");
	toneSlider.onValueChange = [this] { appController.setPreviewVolume(static_cast<float>(toneSlider.getValue())); };
	toneSlider.setDoubleClickReturnValue(true, 0.5);

	tuneButton.setTooltip("Note detection settings (for experimenting)");
	tuneButton.onClick = [this] { if (onOpenDetectionSettings) onOpenDetectionSettings(); };

	for (auto* label : { &presetLabel, &toneLabel }) {
		label->setFont(juce::FontOptions(11.0f));
		label->setJustificationType(juce::Justification::bottomLeft);
		label->setBorderSize({ 0, 1, 1, 0 });
		label->setInterceptsMouseClicks(false, false);
	}
	for (auto* c : std::initializer_list<juce::Component*> { &presetLabel, &presetBox, &toneLabel, &toneSlider, &tuneButton, &keyboard }) {
		c->setWantsKeyboardFocus(false);
		addAndMakeVisible(c);
	}
	presetBox.setMouseClickGrabsKeyboardFocus(false);
	toneSlider.setMouseClickGrabsKeyboardFocus(false);
	tuneButton.setMouseClickGrabsKeyboardFocus(false);

	styleControls();
	syncFromState();
	appState.addChangeListener(this);
}

PianoPanel::~PianoPanel() {
	appState.removeChangeListener(this);
}

void PianoPanel::styleControls() {
	const auto text = themeSettings.getText();
	for (auto* label : { &presetLabel, &toneLabel })
		label->setColour(juce::Label::textColourId, text.withAlpha(0.55f));
	toneSlider.setColour(juce::Slider::trackColourId, themeSettings.getAccent().withAlpha(0.75f));
	toneSlider.setColour(juce::Slider::backgroundColourId, themeSettings.getWaveformBackground().darker(0.5f));
	toneSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
	presetBox.setColour(juce::ComboBox::backgroundColourId, themeSettings.getWaveformBackground().darker(0.3f));
	presetBox.setColour(juce::ComboBox::outlineColourId, text.withAlpha(0.15f));
	presetBox.setColour(juce::ComboBox::textColourId, text);
	tuneButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	tuneButton.setColour(juce::TextButton::textColourOffId, text.withAlpha(0.7f));
	tuneButton.setColour(juce::ComboBox::outlineColourId, text.withAlpha(0.15f));
}

void PianoPanel::syncFromState() {
	presetBox.setSelectedId(static_cast<int>(appController.getNotePreset()) + 1, juce::dontSendNotification);
	if (!toneSlider.isMouseButtonDown())
		toneSlider.setValue(appController.getPreviewVolume(), juce::dontSendNotification);
}

void PianoPanel::changeListenerCallback(juce::ChangeBroadcaster*) {
	syncFromState();
}

void PianoPanel::paint(juce::Graphics& g) {
	const float corner = LyreGlobals::WFM_CORNER_ROUNDNESS;
	g.setColour(themeSettings.getWaveformBackground());
	g.fillRoundedRectangle(box, corner);
	// Divider between the controls column and the keyboard.
	g.setColour(themeSettings.getText().withAlpha(0.08f));
	g.fillRect(box.getX() + LyreGlobals::PIANO_GUTTER_WIDTH - 1.0f, box.getY() + 10.0f, 1.0f, box.getHeight() - 20.0f);
	g.setColour(juce::Colours::black);
	g.drawRoundedRectangle(box, corner, LyreGlobals::BORDER_THICKNESS);
}

void PianoPanel::resized() {
	box = getLocalBounds().toFloat().reduced(0.5f);
	auto area = getLocalBounds().reduced(1);

	auto gutter = area.removeFromLeft(LyreGlobals::PIANO_GUTTER_WIDTH).reduced(10, 8);
	presetLabel.setBounds(gutter.removeFromTop(14));
	presetBox.setBounds(gutter.removeFromTop(22));
	gutter.removeFromTop(4);
	toneLabel.setBounds(gutter.removeFromTop(14));
	toneSlider.setBounds(gutter.removeFromTop(12).reduced(0, 2));
	gutter.removeFromTop(6);
	tuneButton.setBounds(gutter.removeFromTop(20));

	// Keyboard: inset so the keys' rounded ends sit inside the box's corners.
	keyboard.setBounds(area.reduced(8, 6).withTrimmedLeft(2));
}
