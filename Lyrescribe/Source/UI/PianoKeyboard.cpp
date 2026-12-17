#include "UI/PianoKeyboard.h"
#include "GLOBAL_CONSTANTS.h"

#include <cmath>

namespace {
	// Black key position relative to the boundary between its two white neighbours, in white-key
	// widths (real keyboards offset them slightly; it reads as more natural than centring).
	float blackKeyOffset(int note) {
		switch (((note % 12) + 12) % 12) {
			case 1:  return -0.08f; // C#
			case 3:  return  0.08f; // D#
			case 6:  return -0.10f; // F#
			case 8:  return  0.0f;  // G#
			case 10: return  0.10f; // A#
			default: return 0.0f;
		}
	}

	const juce::Colour whiteKeyTop { 0xfff6f7f9 }, whiteKeyBottom { 0xffdcdee3 };
	const juce::Colour blackKeyTop { 0xff2c2e33 }, blackKeyBottom { 0xff131417 };
}

PianoKeyboard::PianoKeyboard(AppState& state, AppController& controller)
	: appState(state), appController(controller), themeSettings(state.getThemeSettings()) {
	themeSettings.onChange = [this] { repaint(); };
	setWantsKeyboardFocus(false); // space bar etc. stay with the main window
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	settings = appController.getNoteAnalysisSettings();
}

PianoKeyboard::~PianoKeyboard() {
	releaseNote();
}

//==============================Layout===========================================
void PianoKeyboard::resized() {
	settings = appController.getNoteAnalysisSettings();
	layoutKeys();
}

void PianoKeyboard::layoutKeys() {
	auto area = getLocalBounds().toFloat();
	spectrumArea = {};
	if (settings.showSpectrumLine) { // optional add-on above the strip (the strip always shows)
		spectrumArea = area.removeFromTop(static_cast<float>(LyreGlobals::PIANO_SPECTRUM_HEIGHT));
		area.removeFromTop(3.0f);
	}
	// A little vertical room around the strip for its bloom.
	stripArea = area.removeFromTop(static_cast<float>(LyreGlobals::PIANO_STRIP_HEIGHT));
	area.removeFromTop(static_cast<float>(LyreGlobals::PIANO_STRIP_GAP));
	keysArea = area;

	int numWhite = 0;
	for (int n = lowestKey; n <= highestKey; ++n)
		if (!isBlackKey(n)) ++numWhite;
	whiteKeyWidth = keysArea.getWidth() / static_cast<float>(numWhite);

	// White keys snapped to whole pixels so the 1px gaps between them stay crisp.
	int whiteIndex = 0;
	for (int n = lowestKey; n <= highestKey; ++n) {
		if (isBlackKey(n)) continue;
		const float x0 = std::round(keysArea.getX() + whiteIndex * whiteKeyWidth);
		const float x1 = std::round(keysArea.getX() + (whiteIndex + 1) * whiteKeyWidth);
		keyBounds[(size_t) n] = { x0, keysArea.getY(), x1 - x0, keysArea.getHeight() };
		++whiteIndex;
	}
	const float blackWidth = std::round(whiteKeyWidth * 0.6f);
	const float blackHeight = std::round(keysArea.getHeight() * 0.62f);
	for (int n = lowestKey; n <= highestKey; ++n) {
		if (!isBlackKey(n)) continue;
		const float boundary = keyBounds[(size_t) n - 1].getRight(); // right edge of the white key below
		const float centre = boundary + blackKeyOffset(n) * whiteKeyWidth;
		keyBounds[(size_t) n] = { std::round(centre - blackWidth * 0.5f), keysArea.getY(), blackWidth, blackHeight };
	}
}

float PianoKeyboard::xForNote(double note) const {
	const double clamped = juce::jlimit(static_cast<double>(lowestKey), static_cast<double>(highestKey), note);
	const int lo = static_cast<int>(std::floor(clamped));
	const int hi = juce::jmin(highestKey, lo + 1);
	const float t = static_cast<float>(clamped - lo);
	return juce::jmap(t, keyBounds[(size_t) lo].getCentreX(), keyBounds[(size_t) hi].getCentreX());
}

int PianoKeyboard::getNoteAt(juce::Point<float> position) const {
	if (!keysArea.contains(position))
		return -1;
	for (int n = lowestKey; n <= highestKey; ++n)
		if (isBlackKey(n) && keyBounds[(size_t) n].contains(position))
			return n;
	for (int n = lowestKey; n <= highestKey; ++n)
		if (!isBlackKey(n) && keyBounds[(size_t) n].contains(position))
			return n;
	return -1;
}

//==============================Animation========================================
void PianoKeyboard::visibilityChanged() {
	if (!isVisible())
		releaseNote();
	lastFrameTimestamp = -1.0;
}

void PianoKeyboard::onFrame(double timestampSeconds) {
	if (!isShowing())
		return;
	const double dt = lastFrameTimestamp < 0.0 ? 0.0 : juce::jlimit(0.0, 0.1, timestampSeconds - lastFrameTimestamp);
	lastFrameTimestamp = timestampSeconds;

	const auto newSettings = appController.getNoteAnalysisSettings();
	if (newSettings.showSpectrumLine != settings.showSpectrumLine) {
		settings = newSettings;
		layoutKeys();
		repaint(); // layout changed: everything moves
	}
	settings = newSettings;

	// Analyse wherever the playhead is shown (works while paused too: a frozen "what's here").
	if (appState.getFileLoadedFlag()) {
		appController.requestNoteAnalysis(appController.getVisualPlaybackPosition());
		if (!appController.getNoteAnalysisFrame(frame))
			frame = NoteAnalysisFrame {};
	} else {
		frame = NoteAnalysisFrame {};
	}

	// Ease every key toward its target: quick attack, slow release, frame-rate independent.
	const auto ease = [dt](float current, float target, float attackMs, float releaseMs) {
		const float tau = 0.001f * juce::jmax(1.0f, target > current ? attackMs : releaseMs);
		return current + (target - current) * static_cast<float>(1.0 - std::exp(-dt / tau));
	};
	// Detected keys light to at least 65%, so a clearly played note always reads strongly; how sure
	// the detector is only adds the last 35%. Fades still run from/to zero.
	const auto keyTarget = [](float level) { return level > 0.0f ? 0.65f + 0.35f * juce::jmin(1.0f, level) : 0.0f; };

	bool stripChanged = false;
	juce::Rectangle<int> dirtyKeys;
	int dirtyCount = 0;
	for (int n = lowestKey; n <= highestKey; ++n) {
		const auto i = static_cast<size_t>(n);
		const float target = keyTarget(frame.level[i]);
		const float level = ease(displayedLevel[i], target, settings.attackMs, settings.releaseMs);
		const float strength = ease(displayedStrength[i], frame.strength[i], settings.attackMs * 0.6f, settings.releaseMs * 0.6f);
		float cents = displayedCents[i];
		if (frame.level[i] > 0.0f)
			cents += (frame.centsOffset[i] - cents) * 0.3f;
		const bool pressed = appController.isPreviewNoteDown(n);

		displayedLevel[i] = level < 0.003f && target == 0.0f ? 0.0f : level;
		displayedStrength[i] = strength < 0.003f && frame.strength[i] == 0.0f ? 0.0f : strength;
		displayedCents[i] = cents;
		const float confidence = ease(displayedConfidence[i], juce::jmin(1.0f, frame.level[i]), settings.attackMs, settings.releaseMs);
		displayedConfidence[i] = confidence < 0.003f && frame.level[i] == 0.0f ? 0.0f : confidence;

		// Repaint a key only when it visibly moved since it was last drawn (or just reached zero).
		const auto moved = [](float shown, float now) { return std::abs(now - shown) > 0.004f || (now == 0.0f && shown != 0.0f); };
		const bool keyChanged = moved(drawnLevel[i], displayedLevel[i]) || pressed != drawnPressed[i]
		                     || (displayedLevel[i] >= 0.25f && std::abs(cents - drawnCents[i]) > 0.5f);
		if (moved(drawnStrength[i], displayedStrength[i])) {
			stripChanged = true;
			drawnStrength[i] = displayedStrength[i];
		}
		if (keyChanged) {
			dirtyKeys = dirtyCount++ == 0 ? dirtyBoundsForKey(n) : dirtyKeys.getUnion(dirtyBoundsForKey(n));
			if (dirtyCount <= 12)
				repaint(dirtyBoundsForKey(n)); // a few keys: exact rectangles
			drawnLevel[i] = displayedLevel[i];
			drawnPressed[i] = pressed;
			drawnCents[i] = cents;
		}
	}
	if (dirtyCount > 12)
		repaint(dirtyKeys); // many keys: one bounding box is cheaper than lots of rectangles
	if (stripChanged)
		repaint(stripArea.expanded(0.0f, 6.0f).getSmallestIntegerContainer()); // + bloom
	if (!spectrumArea.isEmpty() && std::abs(frame.timeSeconds - drawnSpectrumTime) > 1.0e-9) {
		drawnSpectrumTime = frame.timeSeconds;
		repaint(spectrumArea.getSmallestIntegerContainer());
	}
	if (onFrameUpdated)
		onFrameUpdated();
}

juce::Rectangle<int> PianoKeyboard::dirtyBoundsForKey(int note) const {
	// The key, its drop shadow, and (for white keys) the black keys overlapping it are all inside this.
	return keyBounds[(size_t) note].expanded(2.0f, 0.0f).withBottom(keysArea.getBottom() + 2.0f).getSmallestIntegerContainer();
}

//==============================Painting=========================================
juce::Colour PianoKeyboard::litColour() const {
	// The waveform colour pushed toward full saturation: reads as "this note" even on white keys.
	const auto base = themeSettings.getWaveform();
	return juce::Colour::fromHSV(base.getHue(), juce::jmin(1.0f, base.getSaturation() * 1.35f + 0.1f),
	                             juce::jmin(1.0f, base.getBrightness() * 1.05f), 1.0f);
}

juce::Colour PianoKeyboard::stripColour(float strength) const {
	// Dim groove when nothing matches -> lit colour -> near-white hot core for the strongest matches.
	const auto unlit = themeSettings.getWaveformBackground().interpolatedWith(themeSettings.getText(), 0.07f);
	const auto lit = litColour();
	const float s = juce::jlimit(0.0f, 1.0f, strength);
	// Rise quickly out of the groove (sqrt) so weaker matches still read as light, not as grey.
	if (s < 0.7f)
		return unlit.interpolatedWith(lit, std::sqrt(s / 0.7f));
	return lit.interpolatedWith(lit.brighter(1.0f), (s - 0.7f) / 0.3f);
}

void PianoKeyboard::drawStrip(juce::Graphics& g) const {
	const auto bar = stripArea.withTrimmedLeft(keysArea.getX() - stripArea.getX());
	const float radius = bar.getHeight() * 0.5f;

	juce::ColourGradient gradient;
	gradient.point1 = { bar.getX(), bar.getCentreY() };
	gradient.point2 = { bar.getRight(), bar.getCentreY() };
	gradient.isRadial = false;
	gradient.clearColours();
	float peak = 0.0f;
	for (int n = lowestKey; n <= highestKey; ++n) {
		const float s = displayedStrength[(size_t) n];
		peak = juce::jmax(peak, s);
		const double proportion = juce::jlimit(0.0, 1.0, static_cast<double>((keyBounds[(size_t) n].getCentreX() - bar.getX()) / bar.getWidth()));
		gradient.addColour(proportion, stripColour(s));
	}
	if (gradient.getNumColours() < 2)
		return;

	// Soft bloom where it's lit: two wider, fainter layers whose alpha follows the strength,
	// so only the lit parts glow (unlit parts stay a flat groove).
	if (peak > 0.05f) {
		for (const auto [grow, alpha] : { std::pair { 5.0f, 0.16f }, std::pair { 2.5f, 0.3f } }) {
			juce::ColourGradient bloom = gradient;
			const auto glow = litColour();
			for (int i = 0; i < bloom.getNumColours(); ++i) {
				const int note = lowestKey + i;
				bloom.setColour(i, glow.withAlpha(alpha * displayedStrength[(size_t) note]));
			}
			g.setGradientFill(bloom);
			g.fillRoundedRectangle(bar.expanded(0.0f, grow), radius + grow);
		}
	}
	g.setGradientFill(gradient);
	g.fillRoundedRectangle(bar, radius);
}

void PianoKeyboard::drawSpectrumLine(juce::Graphics& g) const {
	const auto area = spectrumArea;
	g.setColour(themeSettings.getWaveformBackground().darker(0.5f));
	g.fillRoundedRectangle(area, 3.0f);

	// Linear amplitude, normalised to the loudest peak (as Transcribe! draws it): played notes stand
	// out as spikes instead of the flat hills a dB scale gives. A mild power keeps quieter notes visible.
	const int first = lowestKey * NoteAnalysisFrame::spectrumBinsPerNote;
	const int last = highestKey * NoteAnalysisFrame::spectrumBinsPerNote;
	const auto amplitude = [this](int i) { // stored as dB in -80..0 mapped to 0..1
		const float v = frame.spectrum[(size_t) i];
		return v <= 0.0f ? 0.0f : std::pow(10.0f, (v * 80.0f - 80.0f) / 20.0f);
	};
	float peak = 1.0e-6f;
	for (int i = first; i <= last; ++i)
		peak = juce::jmax(peak, amplitude(i));

	juce::Path line, fill;
	const float base = area.getBottom() - 1.0f;
	const float height = area.getHeight() - 3.0f;
	fill.startNewSubPath(xForNote(lowestKey), base);
	for (int i = first; i <= last; ++i) {
		const float x = xForNote(static_cast<double>(i) / NoteAnalysisFrame::spectrumBinsPerNote);
		const float y = base - std::pow(amplitude(i) / peak, 0.6f) * height;
		if (i == first) line.startNewSubPath(x, y);
		else line.lineTo(x, y);
		fill.lineTo(x, y);
	}
	fill.lineTo(xForNote(highestKey), base);
	fill.closeSubPath();

	const auto lit = litColour();
	g.setGradientFill(juce::ColourGradient::vertical(lit.withAlpha(0.35f), area.getY(), lit.withAlpha(0.03f), base));
	g.fillPath(fill);
	g.setColour(lit.withAlpha(0.95f));
	g.strokePath(line, juce::PathStrokeType(1.0f));
}

void PianoKeyboard::drawWhiteKey(juce::Graphics& g, int note) const {
	const auto key = keyBounds[(size_t) note].withTrimmedRight(1.0f); // 1px gap
	const float level = displayedLevel[(size_t) note];
	const bool pressed = drawnPressed[(size_t) note];
	const auto lit = litColour();
	const auto press = themeSettings.getAccent();

	auto top = whiteKeyTop, bottom = whiteKeyBottom;
	if (level > 0.0f) {
		top = top.interpolatedWith(lit.brighter(0.25f), level);
		bottom = bottom.interpolatedWith(lit.darker(0.1f), level);
	}
	if (pressed) {
		top = top.interpolatedWith(press.brighter(0.5f), 0.8f);
		bottom = bottom.interpolatedWith(press, 0.8f);
	}
	juce::Path shape;
	shape.addRoundedRectangle(key.getX(), key.getY(), key.getWidth(), key.getHeight(), 3.0f, 3.0f, false, false, true, true);
	g.setGradientFill(juce::ColourGradient::vertical(top, key.getY(), bottom, key.getBottom()));
	g.fillPath(shape);

	// A pressed key looks sunk: a shadow along its top edge.
	if (pressed) {
		g.setGradientFill(juce::ColourGradient::vertical(juce::Colours::black.withAlpha(0.25f), key.getY(),
		                                                 juce::Colours::transparentBlack, key.getY() + 8.0f));
		g.fillRect(key.withHeight(8.0f));
	}

	// Octave labels on the C keys (middle C a little stronger).
	if (note % 12 == 0 && key.getWidth() >= 14.0f) {
		g.setColour(juce::Colours::black.withAlpha(note == 60 ? 0.55f : 0.32f));
		g.setFont(juce::FontOptions(9.5f));
		g.drawText(getNoteName(note), key.withTrimmedBottom(3.0f).removeFromBottom(12.0f), juce::Justification::centred, false);
	}
}

void PianoKeyboard::drawBlackKey(juce::Graphics& g, int note) const {
	const auto key = keyBounds[(size_t) note];
	const float level = displayedLevel[(size_t) note];
	const bool pressed = drawnPressed[(size_t) note];
	const auto lit = litColour();

	auto top = blackKeyTop, bottom = blackKeyBottom;
	if (level > 0.0f) {
		top = top.interpolatedWith(lit, level);
		bottom = bottom.interpolatedWith(lit.darker(0.35f), level);
	}
	if (pressed) {
		top = top.interpolatedWith(themeSettings.getAccent(), 0.85f);
		bottom = bottom.interpolatedWith(themeSettings.getAccent().darker(0.5f), 0.85f);
	}
	juce::Path shape;
	shape.addRoundedRectangle(key.getX(), key.getY(), key.getWidth(), key.getHeight(), 2.0f, 2.0f, false, false, true, true);
	// Drop shadow onto the white keys.
	g.setColour(juce::Colours::black.withAlpha(0.28f));
	g.fillRoundedRectangle(key.translated(1.0f, 1.5f), 2.0f);
	g.setGradientFill(juce::ColourGradient::vertical(top, key.getY(), bottom, key.getBottom()));
	g.fillPath(shape);

	// Bevel: a lighter "front face" at the bottom, and a faint highlight down the left edge.
	const float face = pressed ? 2.0f : juce::jmax(3.0f, key.getHeight() * 0.1f);
	g.setColour(juce::Colours::white.withAlpha(0.10f + 0.1f * level));
	g.fillRoundedRectangle(key.reduced(1.5f, 0.0f).removeFromBottom(face + 1.0f).withTrimmedBottom(1.0f), 1.5f);
	g.setColour(juce::Colours::white.withAlpha(0.07f));
	g.fillRect(key.getX() + 1.0f, key.getY(), 1.0f, key.getHeight() - face - 2.0f);
}

void PianoKeyboard::drawTuningTick(juce::Graphics& g, int note) const {
	const float level = displayedLevel[(size_t) note];
	if (level < 0.25f)
		return;
	const auto key = keyBounds[(size_t) note];
	const bool black = isBlackKey(note);
	const float span = key.getWidth() * 0.38f;
	const float y = key.getY() + 4.0f;
	const float centreX = key.getCentreX() - (black ? 0.0f : 0.5f);
	const auto colour = black ? juce::Colours::white : juce::Colours::black;
	// Faint centre notch, and a marker offset by the measured cents (+-50 cents = +-span).
	g.setColour(colour.withAlpha(0.25f * level));
	g.fillRect(centreX - 0.5f, y, 1.0f, 5.0f);
	const float x = centreX + displayedCents[(size_t) note] / 50.0f * span;
	g.setColour(colour.withAlpha(0.75f * level));
	g.fillRoundedRectangle(x - 1.25f, y - 0.5f, 2.5f, 6.0f, 1.0f);
}

void PianoKeyboard::paint(juce::Graphics& g) {
	// Usually only a few keys or the strip are dirty: skip everything outside the clip.
	const auto clip = g.getClipBounds().toFloat();
	if (!spectrumArea.isEmpty() && clip.intersects(spectrumArea))
		drawSpectrumLine(g);
	if (clip.intersects(stripArea.expanded(0.0f, 6.0f)))
		drawStrip(g);

	const auto visible = [&clip, this](int n) { return clip.intersects(keyBounds[(size_t) n].expanded(2.0f, 2.0f)); };
	for (int n = lowestKey; n <= highestKey; ++n)
		if (!isBlackKey(n) && visible(n)) drawWhiteKey(g, n);
	for (int n = lowestKey; n <= highestKey; ++n)
		if (isBlackKey(n) && visible(n)) drawBlackKey(g, n);
	for (int n = lowestKey; n <= highestKey; ++n)
		if (visible(n)) drawTuningTick(g, n);

	// Hover hint: the note name above the key under the mouse.
	if (hoverNote >= 0 && !drawnPressed[(size_t) hoverNote]) {
		const auto key = keyBounds[(size_t) hoverNote];
		g.setColour((isBlackKey(hoverNote) ? juce::Colours::white : juce::Colours::black).withAlpha(0.6f));
		g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
		g.drawText(getNoteName(hoverNote), key.withHeight(isBlackKey(hoverNote) ? key.getHeight() - 6.0f : 26.0f).withTrimmedTop(12.0f),
		           juce::Justification::centredBottom, false);
	}
}

//==============================Mouse============================================
void PianoKeyboard::pressNote(int note) {
	if (note == mouseNote)
		return;
	releaseNote();
	if (note < 0)
		return;
	mouseNote = note;
	appController.previewNoteOn(note);
}

void PianoKeyboard::releaseNote() {
	if (mouseNote >= 0)
		appController.previewNoteOff(mouseNote);
	mouseNote = -1;
}

// Momentary: the tone sounds only while the mouse is down; dragging glides from key to key.
void PianoKeyboard::mouseDown(const juce::MouseEvent& e) { pressNote(getNoteAt(e.position)); }
void PianoKeyboard::mouseDrag(const juce::MouseEvent& e) { pressNote(getNoteAt(e.position)); }
void PianoKeyboard::mouseUp(const juce::MouseEvent&) { releaseNote(); } // onFrame repaints the key

void PianoKeyboard::mouseMove(const juce::MouseEvent& e) {
	const int note = getNoteAt(e.position);
	if (note != hoverNote) {
		if (hoverNote >= 0) repaint(dirtyBoundsForKey(hoverNote));
		hoverNote = note;
		if (hoverNote >= 0) repaint(dirtyBoundsForKey(hoverNote));
	}
}

void PianoKeyboard::mouseExit(const juce::MouseEvent&) {
	if (hoverNote >= 0) { repaint(dirtyBoundsForKey(hoverNote)); hoverNote = -1; }
}
