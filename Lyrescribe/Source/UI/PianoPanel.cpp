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

	tuneButton.setTooltip("Note detection settings (tuning, for experimenting)");
	tuneButton.onClick = [this] { if (onOpenDetectionSettings) onOpenDetectionSettings(); };

	spectrumButton.setClickingTogglesState(false);
	spectrumButton.setTooltip("Show the spectrum above the strip (sharp spikes = notes being played)");
	spectrumButton.onClick = [this] { appController.setSpectrumLineVisible(!appController.getSpectrumLineVisible()); };

	staffButton.setTooltip("Show the notes on a grand staff beside the keyboard (fainter = less certain)");
	staffButton.onClick = [this] { appController.setStaffVisible(!appController.getStaffVisible()); };
	keyboard.onFrameUpdated = [this] { staff.keyboardFrameUpdated(); };

	neuralButton.onClick = [this] { appController.setNeuralDetection(!appController.getNeuralDetection()); updateNeuralPill(); };

	for (auto* label : { &presetLabel, &toneLabel }) {
		label->setFont(juce::FontOptions(11.0f));
		label->setJustificationType(juce::Justification::bottomLeft);
		label->setBorderSize({ 0, 1, 1, 0 });
		label->setInterceptsMouseClicks(false, false);
	}
	for (auto* c : std::initializer_list<juce::Component*> { &presetLabel, &presetBox, &toneLabel, &toneSlider, &tuneButton,
	                                                         &spectrumButton, &staffButton, &neuralButton, &keyboard }) {
		c->setWantsKeyboardFocus(false);
		addAndMakeVisible(c);
	}
	presetBox.setMouseClickGrabsKeyboardFocus(false);
	toneSlider.setMouseClickGrabsKeyboardFocus(false);
	tuneButton.setMouseClickGrabsKeyboardFocus(false);
	spectrumButton.setMouseClickGrabsKeyboardFocus(false);
	neuralButton.setMouseClickGrabsKeyboardFocus(false);
	staffButton.setMouseClickGrabsKeyboardFocus(false);
	addChildComponent(staff);

	styleControls();
	syncFromState();
	appState.addChangeListener(this);
	appController.addChangeListener(this);
	startTimerHz(4);
}

PianoPanel::~PianoPanel() {
	appState.removeChangeListener(this);
	appController.removeChangeListener(this);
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
	for (auto* button : { &tuneButton, &spectrumButton, &staffButton, &neuralButton }) {
		button->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
		button->setColour(juce::TextButton::buttonOnColourId, themeSettings.getAccent().withAlpha(0.85f));
		button->setColour(juce::TextButton::textColourOffId, text.withAlpha(0.7f));
		button->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
		button->setColour(juce::ComboBox::outlineColourId, text.withAlpha(0.15f));
	}
	updateNeuralPill();
}

void PianoPanel::timerCallback() {
	updateNeuralPill();
}

void PianoPanel::updateNeuralPill() {
	using Status = BasicPitch::Status;
	const auto status = appController.getNeuralStatus();
	const bool enabled = appController.getNeuralDetection();
	juce::String text = "AI", tip;
	bool on = false;
	switch (status) {
		case Status::unavailable:
			text = "AI n/a";
			tip = "Neural detection unavailable: " + appController.getNeuralError() + ". Using DSP detection.";
			break;
		case Status::failed:
			text = "AI !";
			tip = "Neural detection failed: " + appController.getNeuralError() + ". Using DSP detection.";
			break;
		case Status::running:
			text = "AI " + juce::String(juce::roundToInt(appController.getNeuralProgress() * 100.0f)) + "%";
			tip = "Basic Pitch is transcribing the file; the keys use DSP detection until it finishes.";
			break;
		case Status::ready:
			on = enabled;
			tip = enabled ? "Keys show Basic Pitch (neural) notes. Click to compare with DSP detection."
			              : "Keys show DSP detection. Click to use Basic Pitch (neural) notes.";
			break;
		case Status::idle:
			tip = "Basic Pitch (neural) transcription runs when a file is loaded.";
			break;
	}
	if (!enabled && status != Status::unavailable)
		text = "AI off";
	neuralButton.setEnabled(status != Status::unavailable);
	if (neuralButton.getButtonText() != text) neuralButton.setButtonText(text);
	if (neuralButton.getToggleState() != on) neuralButton.setToggleState(on, juce::dontSendNotification);
	neuralButton.setTooltip(tip);

	const bool spectrum = appController.getSpectrumLineVisible();
	if (spectrumButton.getToggleState() != spectrum) spectrumButton.setToggleState(spectrum, juce::dontSendNotification);
	const bool staffOn = appController.getStaffVisible();
	if (staffButton.getToggleState() != staffOn) staffButton.setToggleState(staffOn, juce::dontSendNotification);
}

void PianoPanel::syncFromState() {
	updateNeuralPill();
	presetBox.setSelectedId(static_cast<int>(appController.getNotePreset()) + 1, juce::dontSendNotification);
	if (!toneSlider.isMouseButtonDown())
		toneSlider.setValue(appController.getPreviewVolume(), juce::dontSendNotification);
}

void PianoPanel::changeListenerCallback(juce::ChangeBroadcaster*) {
	syncFromState();
	if (appController.getStaffVisible() != laidOutStaff)
		resized();
}

int PianoPanel::staffWidthFor(int height) {
	return juce::jlimit(LyreGlobals::STAFF_MIN_WIDTH, LyreGlobals::STAFF_MAX_WIDTH, juce::roundToInt(height * 1.35));
}

void PianoPanel::paint(juce::Graphics& g) {
	const float corner = LyreGlobals::WFM_CORNER_ROUNDNESS;
	g.setColour(themeSettings.getWaveformBackground());
	g.fillRoundedRectangle(box, corner);
	// Divider between the controls column and the keyboard.
	g.setColour(themeSettings.getText().withAlpha(0.08f));
	g.fillRect(box.getX() + LyreGlobals::PIANO_GUTTER_WIDTH - 1.0f, box.getY() + 10.0f, 1.0f, box.getHeight() - 20.0f);
	if (staff.isVisible()) // ...and between the keyboard and the staff
		g.fillRect(static_cast<float>(staff.getX()) - 5.0f, box.getY() + 10.0f, 1.0f, box.getHeight() - 20.0f);
	g.setColour(juce::Colours::black);
	g.drawRoundedRectangle(box, corner, LyreGlobals::BORDER_THICKNESS);
}

void PianoPanel::resized() {
	box = getLocalBounds().toFloat().reduced(0.5f);
	auto area = getLocalBounds().reduced(1);

	auto gutter = area.removeFromLeft(LyreGlobals::PIANO_GUTTER_WIDTH).reduced(10, 8);
	auto presetRow = gutter.removeFromTop(14);
	neuralButton.setBounds(presetRow.removeFromRight(44).withTrimmedBottom(1));
	presetLabel.setBounds(presetRow);
	gutter.removeFromTop(1);
	auto presetBoxRow = gutter.removeFromTop(22);
	tuneButton.setBounds(presetBoxRow.removeFromRight(22));
	presetBox.setBounds(presetBoxRow.withTrimmedRight(3));
	gutter.removeFromTop(4);
	toneLabel.setBounds(gutter.removeFromTop(14));
	toneSlider.setBounds(gutter.removeFromTop(12).reduced(0, 2));
	gutter.removeFromTop(6);
	auto buttonRow = gutter.removeFromTop(20);
	spectrumButton.setBounds(buttonRow.removeFromLeft(buttonRow.getWidth() / 2 + 8).withTrimmedRight(2));
	staffButton.setBounds(buttonRow.withTrimmedLeft(2));

	laidOutStaff = appController.getStaffVisible();
	staff.setVisible(laidOutStaff);
	if (laidOutStaff)
		staff.setBounds(area.removeFromRight(staffWidthFor(area.getHeight())).reduced(6, 2));

	// Keyboard: inset so the keys' rounded ends sit inside the box's corners.
	keyboard.setBounds(area.reduced(8, 6).withTrimmedLeft(2));
}
