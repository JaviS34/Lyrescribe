#include "UI/StaffView.h"
#include "UI/PianoKeyboard.h"
#include "State/AppState.h"

namespace {
// Diatonic step of each pitch class, spelled with sharps (C C# D D# E F F# G G# A A# B).
constexpr int stepOfPitchClass[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
constexpr bool sharpOfPitchClass[12] = { false, true, false, true, false, false, true, false, true, false, true, false };

// Diatonic positions (octave * 7 + step, MIDI octaves) of the outer staff lines.
constexpr int trebleBottomLine = 37; // E4
constexpr int trebleTopLine = 45;    // F5
constexpr int bassBottomLine = 25;   // G2
constexpr int bassTopLine = 33;      // A3
constexpr int maxLedgerSteps = 7;    // beyond ~3 ledger lines, write it an octave closer (8va / 8vb)

// Opacity range: barely-there heads stay visible enough to read; certain ones are solid.
constexpr float minAlpha = 0.18f;
}

StaffView::StaffView(AppState& state, const PianoKeyboard& kb)
	: appState(state), keyboard(kb), themeSettings(state.getThemeSettings()) {
	themeSettings.onChange = [this] { repaint(); };
	setInterceptsMouseClicks(false, false);
	// Unicode musical symbols (macOS supplies them by font fallback). Their outlines are scaled into
	// place below, so the clefs sit correctly on the staff whatever font provides them.
	trebleClef = glyphOutline(0x1D11E);
	bassClef = glyphOutline(0x1D122);
	setOpaque(false);
}

StaffView::Placement StaffView::place(int note) {
	Placement p;
	const int pc = note % 12;
	p.sharp = sharpOfPitchClass[pc];
	p.step = (note / 12) * 7 + stepOfPitchClass[pc];
	p.treble = note >= 60;
	if (p.treble)
		while (p.step > trebleTopLine + maxLedgerSteps) { p.step -= 7; ++p.ottava; }
	else
		while (p.step < bassBottomLine - maxLedgerSteps) { p.step += 7; --p.ottava; }
	return p;
}

juce::Path StaffView::glyphOutline(juce::juce_wchar character) {
	juce::GlyphArrangement glyphs;
	glyphs.addLineOfText(juce::FontOptions(100.0f), juce::String::charToString(character), 0.0f, 0.0f);
	juce::Path path;
	glyphs.createPath(path);
	return path;
}

float StaffView::yForStep(int step, bool treble) const {
	return treble ? trebleBottomY - static_cast<float>(step - trebleBottomLine) * halfSpace
	              : bassTopY + static_cast<float>(bassTopLine - step) * halfSpace;
}

void StaffView::resized() {
	area = getLocalBounds().toFloat().reduced(4.0f, 6.0f);
	// Vertical budget in half-spaces: 8 per staff, room for ledger lines/8va outside (+6 each side),
	// and a 4-space gap between the staves (middle C's ledger line from either side fits in it).
	constexpr float gapHalfSpaces = 8.0f;
	constexpr float halfSpacesTall = 8.0f + 8.0f + gapHalfSpaces + 2.0f * 6.0f;
	halfSpace = juce::jlimit(2.5f, 7.0f, area.getHeight() / halfSpacesTall);
	const float centreY = area.getCentreY();
	trebleBottomY = centreY - gapHalfSpaces * 0.5f * halfSpace;
	bassTopY = centreY + gapHalfSpaces * 0.5f * halfSpace;
	std::fill(drawnAlpha.begin(), drawnAlpha.end(), -1.0f); // force the next frame check to repaint
	repaint();
}

void StaffView::keyboardFrameUpdated() {
	if (!isShowing())
		return;
	bool changed = false;
	for (int n = PianoKeyboard::lowestKey; n <= PianoKeyboard::highestKey; ++n) {
		const float c = keyboard.getNoteConfidence(n);
		const float alpha = c <= 0.0f ? 0.0f : minAlpha + (1.0f - minAlpha) * c;
		if (std::abs(alpha - drawnAlpha[(size_t) n]) > 0.01f || (alpha == 0.0f) != (drawnAlpha[(size_t) n] == 0.0f)) {
			changed = true;
			break;
		}
	}
	if (changed)
		repaint();
}

void StaffView::paint(juce::Graphics& g) {
	const auto ink = themeSettings.getText();
	const float left = area.getX(), right = area.getRight();

	// Staff lines and the brace-side barline joining the two staves.
	g.setColour(ink.withAlpha(0.45f));
	for (int i = 0; i < 5; ++i) {
		g.fillRect(left, yForStep(trebleBottomLine + 2 * i, true) - 0.5f, right - left, 1.0f);
		g.fillRect(left, yForStep(bassBottomLine + 2 * i, false) - 0.5f, right - left, 1.0f);
	}
	const float topY = yForStep(trebleTopLine, true), bottomY = yForStep(bassBottomLine, false);
	g.fillRect(left, topY - 0.5f, 1.2f, bottomY - topY + 1.0f);

	// Clefs, fitted to their engraved extents: the treble clef runs from ~1.5 spaces above the top
	// line to ~1.5 below the bottom line; the bass clef (with its dots) from the top line down ~3.2
	// spaces, its dots either side of the F line.
	g.setColour(ink.withAlpha(0.75f));
	const float clefX = left + halfSpace * 1.0f;
	const auto fitClef = [&](const juce::Path& clef, float top, float bottom) {
		const auto b = clef.getBounds();
		if (b.isEmpty())
			return;
		const float scale = (bottom - top) / b.getHeight();
		g.fillPath(clef, juce::AffineTransform::translation(-b.getX(), -b.getY()).scaled(scale).translated(clefX, top));
	};
	fitClef(trebleClef, yForStep(trebleTopLine, true) - 3.0f * halfSpace, yForStep(trebleBottomLine, true) + 3.0f * halfSpace);
	fitClef(bassClef, yForStep(bassTopLine, false) - 0.1f * halfSpace, yForStep(bassTopLine, false) + 6.4f * halfSpace);

	// The chord: heads in a column; a second (step apart) goes to the right side of the stem line,
	// as in printed music. Accidentals stack leftwards in columns so they don't collide.
	const float headW = halfSpace * 2.7f, headH = halfSpace * 2.0f;
	const float chordX = left + (right - left) * 0.62f;
	const juce::String sharpSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x266F));

	for (const bool treble : { true, false }) {
		int prevStep = -1000;
		bool prevShifted = false;
		std::array<float, 8> accidentalColumnLowestY {}; // lowest y used by an accidental in each column
		accidentalColumnLowestY.fill(-1.0e9f);
		const int ledgerLo = treble ? trebleBottomLine : bassBottomLine;
		const int ledgerHi = treble ? trebleTopLine : bassTopLine;

		// Walk from the top note down so accidental columns fill naturally.
		for (int n = PianoKeyboard::highestKey; n >= PianoKeyboard::lowestKey; --n) {
			const float confidence = keyboard.getNoteConfidence(n);
			const float alpha = confidence <= 0.0f ? 0.0f : minAlpha + (1.0f - minAlpha) * confidence;
			drawnAlpha[(size_t) n] = alpha;
			if (alpha <= 0.0f)
				continue;
			const auto p = place(n);
			if (p.treble != treble)
				continue;

			const float y = yForStep(p.step, treble);
			const bool shifted = (prevStep - p.step == 1) && !prevShifted;
			prevShifted = shifted;
			prevStep = p.step;
			const float x = chordX + (shifted ? headW * 0.92f : 0.0f);
			const auto colour = ink.withMultipliedAlpha(alpha);

			// Ledger lines out to this note.
			g.setColour(ink.withAlpha(0.45f * juce::jmax(alpha, 0.4f)));
			for (int s = ledgerHi + 2; s <= p.step; s += 2)
				g.fillRect(x - headW * 0.35f, yForStep(s, treble) - 0.5f, headW * 1.7f, 1.0f);
			for (int s = ledgerLo - 2; s >= p.step; s -= 2)
				g.fillRect(x - headW * 0.35f, yForStep(s, treble) - 0.5f, headW * 1.7f, 1.0f);

			// Whole-note head: a tilted ring.
			g.setColour(colour);
			juce::Path head;
			head.addEllipse(-headW * 0.5f, -headH * 0.5f, headW, headH);
			juce::Path hole;
			hole.addEllipse(-headW * 0.22f, -headH * 0.36f, headW * 0.44f, headH * 0.72f);
			hole.applyTransform(juce::AffineTransform::rotation(-0.6f));
			head.addPath(hole);
			head.setUsingNonZeroWinding(false);
			g.fillPath(head, juce::AffineTransform::translation(x + headW * 0.5f, y));

			if (p.sharp) {
				size_t col = 0;
				while (col + 1 < accidentalColumnLowestY.size() && y - accidentalColumnLowestY[col] < halfSpace * 5.0f)
					++col;
				accidentalColumnLowestY[col] = y;
				const float w = halfSpace * 2.2f;
				g.setFont(juce::FontOptions(halfSpace * 4.2f));
				g.drawText(sharpSign, juce::Rectangle<float>(chordX - w * (static_cast<float>(col) + 1.15f), y - halfSpace * 2.6f, w, halfSpace * 5.0f),
				           juce::Justification::centred, false);
			}
			if (p.ottava != 0) {
				g.setFont(juce::FontOptions(juce::jmax(8.0f, halfSpace * 2.2f), juce::Font::italic));
				const juce::String mark = std::abs(p.ottava) >= 2 ? (p.ottava > 0 ? "15ma" : "15mb") : (p.ottava > 0 ? "8va" : "8vb");
				g.drawText(mark, juce::Rectangle<float>(x + headW * 1.15f, y - halfSpace * 1.5f, halfSpace * 7.0f, halfSpace * 3.0f),
				           juce::Justification::centredLeft, false);
			}
		}
	}
}
