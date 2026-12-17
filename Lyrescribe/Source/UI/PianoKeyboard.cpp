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
	themeSettings.onChange = [this] { styleScrollBar(); repaint(); };
	setWantsKeyboardFocus(false); // space bar etc. stay with the main window
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	settings = appController.getNoteAnalysisSettings();
	scrollBar.setAutoHide(false);
	scrollBar.setSingleStepSize(1.0);
	scrollBar.addListener(this);
	scrollBar.setWantsKeyboardFocus(false);
	scrollBar.setMouseCursor(juce::MouseCursor::NormalCursor);
	addChildComponent(scrollBar);
	styleScrollBar();
}

PianoKeyboard::~PianoKeyboard() {
	scrollBar.removeListener(this);
	releaseNote();
}

void PianoKeyboard::styleScrollBar() {
	scrollBar.setColour(juce::ScrollBar::thumbColourId, themeSettings.getText().withAlpha(0.35f));
	scrollBar.setColour(juce::ScrollBar::trackColourId, themeSettings.getText().withAlpha(0.06f));
}

//==============================Layout===========================================
void PianoKeyboard::resized() {
	settings = appController.getNoteAnalysisSettings();
	layoutKeys();
}

int PianoKeyboard::countWhiteKeys() {
	int count = 0;
	for (int n = lowestKey; n <= highestKey; ++n)
		if (!isBlackKey(n)) ++count;
	return count;
}

int PianoKeyboard::whiteIndexOf(int note) {
	int index = -1;
	for (int n = lowestKey; n <= juce::jmin(note, highestKey); ++n)
		if (!isBlackKey(n)) ++index;
	return juce::jmax(0, index);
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

	// Key width: the user's zoom, else the default; never so narrow that keys don't fill the width,
	// never so wide that fewer than PIANO_MIN_VISIBLE_WHITE_KEYS show.
	const int numWhite = countWhiteKeys();
	const float available = area.getWidth();
	const float fitAll = available / static_cast<float>(numWhite);
	const float widest = juce::jmax(fitAll, available / LyreGlobals::PIANO_MIN_VISIBLE_WHITE_KEYS);
	whiteKeyWidth = juce::jlimit(fitAll, widest, userWhiteKeyWidth > 0.0f ? userWhiteKeyWidth : LyreGlobals::PIANO_DEFAULT_WHITE_KEY_WIDTH);
	const double visibleWhite = available / whiteKeyWidth;
	const bool scrolls = visibleWhite < numWhite - 0.01;

	if (scrolls) // the scroll bar takes a thin row under the keys
		scrollBar.setBounds(area.removeFromBottom(static_cast<float>(LyreGlobals::PIANO_SCROLLBAR_HEIGHT + 2)).withTrimmedTop(2.0f).toNearestInt());
	scrollBar.setVisible(scrolls);
	keysArea = area;

	if (firstWhite < 0.0) // first layout: centre on middle C
		firstWhite = whiteIndexOf(60) + 0.5 - visibleWhite * 0.5;
	firstWhite = juce::jlimit(0.0, juce::jmax(0.0, numWhite - visibleWhite), firstWhite);
	scrollBar.setRangeLimits(0.0, numWhite, juce::dontSendNotification);
	scrollBar.setCurrentRange(firstWhite, visibleWhite, juce::dontSendNotification);

	// White keys snapped to whole pixels so the 1px gaps between them stay crisp.
	const double originX = keysArea.getX() - firstWhite * whiteKeyWidth;
	int whiteIndex = 0;
	for (int n = lowestKey; n <= highestKey; ++n) {
		if (isBlackKey(n)) continue;
		const float x0 = static_cast<float>(std::round(originX + whiteIndex * whiteKeyWidth));
		const float x1 = static_cast<float>(std::round(originX + (whiteIndex + 1) * whiteKeyWidth));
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

void PianoKeyboard::scrollBarMoved(juce::ScrollBar*, double newRangeStart) {
	if (std::abs(newRangeStart - firstWhite) < 1.0e-6)
		return;
	firstWhite = newRangeStart;
	layoutKeys();
	repaint();
}

void PianoKeyboard::zoomTo(float whiteKeys, float anchorX) {
	if (keysArea.getWidth() <= 0.0f)
		return;
	const double anchorWhite = firstWhite + (anchorX - keysArea.getX()) / whiteKeyWidth;
	userWhiteKeyWidth = keysArea.getWidth() / juce::jmax(1.0f, whiteKeys);
	layoutKeys(); // clamps the width
	firstWhite = anchorWhite - (anchorX - keysArea.getX()) / whiteKeyWidth;
	layoutKeys(); // clamps the scroll
	repaint();
}

void PianoKeyboard::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
	if (e.mods.isCommandDown()) {
		zoomTo(getVisibleWhiteKeys() * std::exp(-wheel.deltaY * 1.5f), e.position.x);
		updateHover(e.position);
		return;
	}
	// Pan: horizontal swipes, or plain vertical wheel turns.
	const float delta = std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? wheel.deltaX : wheel.deltaY;
	firstWhite -= delta * getVisibleWhiteKeys() * 0.5;
	layoutKeys();
	repaint();
	updateHover(e.position);
}

void PianoKeyboard::updateHover(juce::Point<float> position) {
	const int note = getNoteAt(position);
	if (note == hoverNote)
		return;
	hoverNote = note; // the caller repaints everything after a zoom/scroll
	repaint();
}

void PianoKeyboard::mouseMagnify(const juce::MouseEvent& e, float scaleFactor) {
	if (scaleFactor <= 0.0f)
		return;
	zoomTo(getVisibleWhiteKeys() / scaleFactor, e.position.x);
	updateHover(e.position);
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
	// Glow at an edge when lit notes are scrolled out of view on that side.
	float left = 0.0f, right = 0.0f;
	for (int n = lowestKey; n <= highestKey; ++n) {
		const float level = displayedLevel[(size_t) n];
		if (level <= 0.0f) continue;
		const auto& key = keyBounds[(size_t) n];
		if (key.getCentreX() < keysArea.getX()) left = juce::jmax(left, level);
		else if (key.getCentreX() > keysArea.getRight()) right = juce::jmax(right, level);
	}
	if (std::abs(left - edgeGlowLeft) > 0.01f || (left == 0.0f) != (edgeGlowLeft == 0.0f)) {
		edgeGlowLeft = left;
		repaint(keysArea.withWidth(20.0f).getSmallestIntegerContainer());
	}
	if (std::abs(right - edgeGlowRight) > 0.01f || (right == 0.0f) != (edgeGlowRight == 0.0f)) {
		edgeGlowRight = right;
		repaint(keysArea.withLeft(keysArea.getRight() - 20.0f).getSmallestIntegerContainer());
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
		const float centreX = keyBounds[(size_t) n].getCentreX();
		if (centreX < bar.getX() - whiteKeyWidth || centreX > bar.getRight() + whiteKeyWidth)
			continue; // scrolled out of view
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

	// Octave labels on the C keys, sized to the key (middle C bolder). Skipped while hovered: the
	// hover pill shows the name there instead.
	if (note % 12 == 0 && note != hoverNote && key.getWidth() >= 12.0f) {
		const float size = juce::jlimit(9.0f, 12.5f, key.getWidth() * 0.45f);
		g.setColour(juce::Colour(0xff3a3d44).withAlpha(note == 60 ? 0.95f : 0.75f));
		g.setFont(juce::FontOptions(size, note == 60 ? juce::Font::bold : juce::Font::plain));
		const auto label = keyBounds[(size_t) note].withTrimmedBottom(juce::jmax(4.0f, key.getHeight() * 0.06f)).removeFromBottom(size + 2.0f);
		if (label.getX() < keysArea.getX() || label.getRight() > keysArea.getRight())
			return; // partly scrolled out of view: a cut-off label only confuses
		g.drawText(getNoteName(note), label, juce::Justification::centredBottom, false);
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

	drawEdgeGlow(g);

	// Hover hint: the note name in a small dark pill near the bottom of the key under the mouse,
	// readable on white, black and lit keys alike (it may be wider than a narrow key).
	if (hoverNote >= 0) {
		const auto pill = hoverLabelBounds(hoverNote).toFloat().reduced(1.0f);
		g.setColour(juce::Colour(0xff1b1d21).withAlpha(0.88f));
		g.fillRoundedRectangle(pill, pill.getHeight() * 0.5f);
		g.setColour(juce::Colours::white.withAlpha(0.95f));
		g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		g.drawText(getNoteName(hoverNote), pill, juce::Justification::centred, false);
	}
}

juce::Rectangle<int> PianoKeyboard::hoverLabelBounds(int note) const {
	const auto key = keyBounds[(size_t) note];
	const float width = juce::GlyphArrangement::getStringWidth(juce::FontOptions(11.0f, juce::Font::bold), getNoteName(note)) + 12.0f;
	const float height = 17.0f;
	const float bottom = key.getBottom() - juce::jmax(4.0f, key.getHeight() * 0.06f);
	auto pill = juce::Rectangle<float>(width + 2.0f, height + 2.0f).withCentre({ key.getCentreX(), bottom - height * 0.5f });
	pill = pill.withX(juce::jlimit(keysArea.getX(), juce::jmax(keysArea.getX(), keysArea.getRight() - pill.getWidth()), pill.getX()));
	return pill.getSmallestIntegerContainer();
}

void PianoKeyboard::drawEdgeGlow(juce::Graphics& g) const {
	// Lit notes scrolled out of view: a glow fading in from that edge.
	constexpr float width = 18.0f;
	const auto lit = litColour();
	if (edgeGlowLeft > 0.0f) {
		const auto r = keysArea.withWidth(width);
		g.setGradientFill(juce::ColourGradient::horizontal(lit.withAlpha(0.85f * edgeGlowLeft), r.getX(), lit.withAlpha(0.0f), r.getRight()));
		g.fillRect(r);
	}
	if (edgeGlowRight > 0.0f) {
		const auto r = keysArea.withLeft(keysArea.getRight() - width);
		g.setGradientFill(juce::ColourGradient::horizontal(lit.withAlpha(0.0f), r.getX(), lit.withAlpha(0.85f * edgeGlowRight), r.getRight()));
		g.fillRect(r);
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
		if (hoverNote >= 0) repaint(dirtyBoundsForKey(hoverNote).getUnion(hoverLabelBounds(hoverNote)));
		hoverNote = note;
		if (hoverNote >= 0) repaint(dirtyBoundsForKey(hoverNote).getUnion(hoverLabelBounds(hoverNote)));
	}
}

void PianoKeyboard::mouseExit(const juce::MouseEvent&) {
	if (hoverNote >= 0) { repaint(dirtyBoundsForKey(hoverNote).getUnion(hoverLabelBounds(hoverNote))); hoverNote = -1; }
}
