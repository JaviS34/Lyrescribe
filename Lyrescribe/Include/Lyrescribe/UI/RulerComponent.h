#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "GLOBAL_CONSTANTS.h"
#include "Playback/AppController.h"
#include "State/AppState.h"
#include "UI/TimeAxis.h"
#include "Util/TimeFormat.h"

/**
 * Seconds-based timeline ruler drawn above the waveform, plus the loop-region handles.
 *
 * Display: WaveformDisplay owns the visible time range and pushes it here via
 * setVisibleRange(), so zooming the waveform automatically rescales the ruler. Tick
 * spacing is picked from a table of "nice" steps (10 ms .. 1 h) so labels never crowd.
 *
 * Interaction (loop region lives in AppController; it always exists once a file is loaded):
 *   - click / drag outside the region -> nothing (seeking is done on the waveform)
 *   - drag inside the region          -> move the whole region (a click without a drag seeks)
 *   - drag a handle                   -> resize that edge (dragging past the other edge swaps them)
 *   - Cmd + drag                      -> draw a new loop region
 *   - Cmd + click / Cmd + Shift+click -> set loop start / loop end at that point
 * None of these toggle looping itself; that's the Loop button. Handles are drawn in the accent
 * colour while looping is on and greyed out while it's off.
 *
 * Layout contract: the ruler spans the same x/width as WaveformDisplay and maps time into
 * getPlotPixels(), which uses the same inset as WaveformDisplay's plot area. Its bottom
 * edge is square and has no border: WaveformDisplay's top border is the divider, so the two
 * read as one panel.
 */
class RulerComponent : public juce::Component {
public:
	RulerComponent(AppState& state, AppController& controller)
		: appState(state), appController(controller), themeSettings(state.getThemeSettings()) {
		themeSettings.onChange = [this] { repaint(); };
	}

	/** An empty range means "nothing loaded": only the background is drawn. */
	void setVisibleRange(juce::Range<double> newRange) {
		if (newRange == visibleRange)
			return;
		visibleRange = newRange;
		repaint();
	}

	juce::Range<double> getVisibleRange() const { return visibleRange; }

	void paint(juce::Graphics& g) override {
		const auto box = getBox();
		juce::Path outline;
		// Square bottom corners; the box extends half a pixel past the bottom edge so no
		// bottom border is visible - the waveform's top border acts as the divider.
		outline.addRoundedRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(),
		                            LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::WFM_CORNER_ROUNDNESS,
		                            true, true, false, false);

		g.setColour(themeSettings.getWaveformBackground());
		g.fillPath(outline);

		if (!visibleRange.isEmpty()) {
			g.saveState();
			g.reduceClipRegion(outline);
			paintLoopBand(g);
			paintTicks(g, box);
			paintLoopHandles(g);
			g.restoreState();
		}

		g.setColour(juce::Colours::black);
		g.strokePath(outline, juce::PathStrokeType(LyreGlobals::BORDER_THICKNESS));
	}

	//==========================Mouse: seek / loop region===========================
	void mouseMove(const juce::MouseEvent& e) override { updateCursor(e.position.x, e.mods); }

	void modifierKeysChanged(const juce::ModifierKeys& mods) override {
		if (isMouseOver())
			updateCursor(static_cast<float>(getMouseXYRelative().x), mods);
	}

	void mouseExit(const juce::MouseEvent&) override {
		setMouseCursor(juce::MouseCursor::NormalCursor);
	}

	void mouseDown(const juce::MouseEvent& e) override {
		dragState = DragState::idle;
		if (!canInteract() || !e.mods.isLeftButtonDown())
			return;

		const double t = xToTime(e.position.x);

		if (e.mods.isCommandDown()) {
			// Cmd: redefine the loop. Drag draws a new region; a click sets one edge (see mouseUp).
			fixedEdgeTime = t;
			dragState = DragState::pendingLoopEdit;
			return;
		}

		switch (handleAt(e.position.x)) {
			case Handle::start:
				// Resizing from the start handle: the end edge stays put.
				fixedEdgeTime = appController.getLoopEndPosition();
				dragState = DragState::resizingLoop;
				return;
			case Handle::end:
				fixedEdgeTime = appController.getLoopStartPosition();
				dragState = DragState::resizingLoop;
				return;
			case Handle::none:
				break;
		}

		if (isInsideLoop(e.position.x)) {
			// Might move the region (drag) or seek (click); decided once the mouse moves.
			grabOffset = t - appController.getLoopStartPosition();
			dragState = DragState::pendingLoopMove;
			return;
		}

		// Outside the region without a modifier: intentionally does nothing (no seek, no playback).
	}

	void mouseDrag(const juce::MouseEvent& e) override {
		const double t = xToTime(e.position.x);
		const bool pastThreshold = e.getDistanceFromDragStart() >= LyreGlobals::RULER_DRAG_THRESHOLD;

		switch (dragState) {
			case DragState::idle:
				return;
			case DragState::pendingLoopEdit:
				if (!pastThreshold)
					return;
				dragState = DragState::resizingLoop; // Cmd+drag: anchor is the mouse-down point
				break;
			case DragState::pendingLoopMove:
				if (!pastThreshold)
					return;
				dragState = DragState::movingLoop;
				break;
			case DragState::movingLoop:
			case DragState::resizingLoop:
				break;
		}

		if (dragState == DragState::movingLoop)
			appController.moveLoopRegion(t - grabOffset);
		else
			// Region spans the fixed edge and the mouse; crossing the fixed edge swaps sides.
			appController.setLoopRegion(juce::jmin(t, fixedEdgeTime), juce::jmax(t, fixedEdgeTime));
		repaint();
	}

	void mouseUp(const juce::MouseEvent& e) override {
		const double t = xToTime(e.position.x);
		switch (dragState) {
			case DragState::pendingLoopMove:
				// Clicked inside the region without dragging: seek there.
				appController.beginMouseScrub(t);
				appController.endMouseScrub(t);
				break;
			case DragState::pendingLoopEdit:
				// Cmd+click sets the loop start, Cmd+Shift+click the loop end.
				if (e.mods.isShiftDown())
					appController.setLoopRegion(appController.getLoopStartPosition(), t);
				else
					appController.setLoopRegion(t, appController.getLoopEndPosition());
				repaint();
				break;
			case DragState::idle:
			case DragState::movingLoop:
			case DragState::resizingLoop:
				break;
		}
		dragState = DragState::idle;
		updateCursor(e.position.x, e.mods);
	}

	/** The smallest tick spacing currently drawn (minor ticks if visible, else major), in seconds:
	    "one unit" at this zoom, used as the keyboard scrub step. */
	double getVisibleTickStepSeconds() const {
		const auto pixels = getPlotPixels();
		if (visibleRange.isEmpty() || pixels.getLength() <= 0.0f)
			return 0.0;
		const double pixelsPerSecond = pixels.getLength() / visibleRange.getLength();
		const auto step = chooseStep(pixelsPerSecond);
		const double minor = step.major / step.minorDivisions;
		return minor * pixelsPerSecond >= LyreGlobals::RULER_MIN_TICK_SPACING ? minor : step.major;
	}

private:
	struct TickStep {
		double major;       // seconds between labelled ticks
		int minorDivisions; // unlabelled ticks per major step
	};

	// Ordered smallest -> largest; the first one whose labels have enough room wins.
	static constexpr TickStep tickSteps[] = {
		{ 0.01, 5 }, { 0.02, 4 }, { 0.05, 5 }, { 0.1, 5 }, { 0.2, 4 }, { 0.5, 5 },
		{ 1.0, 5 }, { 2.0, 4 }, { 5.0, 5 }, { 10.0, 5 }, { 15.0, 3 }, { 30.0, 3 },
		{ 60.0, 4 }, { 120.0, 4 }, { 300.0, 5 }, { 600.0, 5 }, { 900.0, 3 },
		{ 1800.0, 3 }, { 3600.0, 4 },
	};

	enum class Handle { none, start, end };
	enum class DragState {
		idle,
		pendingLoopMove, // pressed inside the region; becomes movingLoop on drag, a seek on release
		movingLoop,
		resizingLoop,    // dragging a handle, or Cmd+dragging a new region
		pendingLoopEdit, // Cmd held; becomes resizingLoop on drag, sets one edge on release
	};

	// Half-pixel inset so 1px borders land on whole pixels; height runs past the bottom edge.
	juce::Rectangle<float> getBox() const {
		return { 0.5f, 0.5f, static_cast<float>(getWidth()) - 1.0f, static_cast<float>(getHeight()) };
	}

	juce::Range<float> getPlotPixels() const {
		const auto plot = getBox().reduced(LyreGlobals::WFM_PLOT_INSET_X, 0.0f);
		return { plot.getX(), plot.getRight() };
	}

	float timeToX(double seconds) const { return TimeAxis::timeToX(seconds, visibleRange, getPlotPixels()); }

	double xToTime(float x) const {
		const double t = TimeAxis::xToTime(x, visibleRange, getPlotPixels());
		return juce::jlimit(0.0, appState.getLoadedFileLengthSeconds(),
		                    juce::jlimit(visibleRange.getStart(), visibleRange.getEnd(), t));
	}

	bool canInteract() const { return appState.getFileLoadedFlag() && !visibleRange.isEmpty(); }

	bool isInsideLoop(float x) const {
		return canInteract() && appController.hasLoopRegion()
		    && x > timeToX(appController.getLoopStartPosition())
		    && x < timeToX(appController.getLoopEndPosition());
	}

	void updateCursor(float x, const juce::ModifierKeys& mods) {
		if (!canInteract())
			setMouseCursor(juce::MouseCursor::NormalCursor);
		else if (mods.isCommandDown())
			setMouseCursor(juce::MouseCursor::CrosshairCursor);
		else if (handleAt(x) != Handle::none)
			setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
		else if (isInsideLoop(x))
			setMouseCursor(juce::MouseCursor::DraggingHandCursor);
		else
			setMouseCursor(juce::MouseCursor::NormalCursor);
	}

	Handle handleAt(float x) const {
		if (!canInteract() || !appController.hasLoopRegion())
			return Handle::none;
		const float startDist = std::abs(x - timeToX(appController.getLoopStartPosition()));
		const float endDist = std::abs(x - timeToX(appController.getLoopEndPosition()));
		const float hit = LyreGlobals::LOOP_HANDLE_HIT_WIDTH;
		if (startDist > hit && endDist > hit)
			return Handle::none;
		return startDist <= endDist ? Handle::start : Handle::end;
	}

	static TickStep chooseStep(double pixelsPerSecond) {
		for (const auto& step : tickSteps)
			if (step.major * pixelsPerSecond >= LyreGlobals::RULER_MIN_LABEL_SPACING)
				return step;
		return tickSteps[std::size(tickSteps) - 1];
	}

	static int decimalsFor(double majorStep) {
		if (majorStep >= 1.0) return 0;
		if (majorStep >= 0.1) return 1;
		return 2;
	}

	juce::Colour loopColour() const {
		return themeSettings.getLoopColour(appController.getLoopingFlag());
	}

	void paintLoopBand(juce::Graphics& g) const {
		if (!appController.hasLoopRegion())
			return;
		const float x1 = timeToX(appController.getLoopStartPosition());
		const float x2 = timeToX(appController.getLoopEndPosition());
		g.setColour(loopColour().withMultipliedAlpha(0.35f));
		g.fillRect(juce::Rectangle<float>::leftTopRightBottom(x1, 0.0f, x2, static_cast<float>(getHeight())));
	}

	void paintLoopHandles(juce::Graphics& g) const {
		if (!appController.hasLoopRegion())
			return;
		const auto colour = loopColour();
		const float height = static_cast<float>(getHeight());
		const float flag = LyreGlobals::LOOP_HANDLE_FLAG_SIZE;

		const auto drawHandle = [&](double seconds, bool pointsRight) {
			const float x = timeToX(seconds);
			g.setColour(colour);
			g.fillRect(juce::Rectangle<float>(x - 1.0f, 0.0f, 2.0f, height));
			// Small flag at the top pointing into the region, so start/end are distinguishable.
			juce::Path p;
			const float dir = pointsRight ? 1.0f : -1.0f;
			p.addTriangle(x, 0.0f, x + dir * flag, 0.0f, x, flag);
			g.fillPath(p);
		};

		drawHandle(appController.getLoopStartPosition(), true);
		drawHandle(appController.getLoopEndPosition(), false);
	}

	void paintTicks(juce::Graphics& g, juce::Rectangle<float> box) const {
		const auto pixels = getPlotPixels();
		const double pixelsPerSecond = pixels.getLength() / visibleRange.getLength();
		if (pixelsPerSecond <= 0.0)
			return;

		const auto step = chooseStep(pixelsPerSecond);
		const double minor = step.major / step.minorDivisions;
		const bool drawMinor = minor * pixelsPerSecond >= LyreGlobals::RULER_MIN_TICK_SPACING;
		const int decimals = decimalsFor(step.major);

		// Ticks stop at the component's bottom edge, right on top of the waveform's border.
		const float bottom = static_cast<float>(getHeight());
		const float majorLength = bottom * 0.45f;
		const float minorLength = bottom * 0.2f;
		const auto textColour = themeSettings.getText();

		const juce::Font font{ juce::FontOptions(11.0f) };
		g.setFont(font);

		// Integer tick index avoids floating-point drift accumulating across the range.
		constexpr double epsilon = 1e-9;
		const auto first = static_cast<juce::int64>(std::ceil(visibleRange.getStart() / minor - epsilon));
		for (auto i = first;; ++i) {
			const double t = static_cast<double>(i) * minor;
			if (t > visibleRange.getEnd() + epsilon)
				break;

			const bool isMajor = (i % step.minorDivisions) == 0;
			if (!isMajor && !drawMinor)
				continue;

			const float x = TimeAxis::timeToX(t, visibleRange, pixels);
			const float length = isMajor ? majorLength : minorLength;

			g.setColour(textColour.withAlpha(isMajor ? 0.8f : 0.4f));
			g.drawLine(x, bottom - length, x, bottom, 1.0f);

			if (isMajor) {
				// Skip a label that would be cut off by the right edge rather than truncating it.
				const auto label = TimeFormat::formatClock(t, decimals);
				const float labelWidth = juce::GlyphArrangement::getStringWidth(font, label);
				const float labelX = x + 3.0f;
				if (labelX + labelWidth > box.getRight() - LyreGlobals::WFM_PLOT_INSET_X)
					continue;

				g.setColour(textColour.withAlpha(0.85f));
				g.drawText(label, juce::Rectangle<float>{ labelX, box.getY(), labelWidth + 1.0f, bottom - majorLength - box.getY() },
				           juce::Justification::bottomLeft, false);
			}
		}
	}

	AppState& appState;
	AppController& appController;
	ThemeSettings themeSettings;
	juce::Range<double> visibleRange;

	DragState dragState = DragState::idle;
	double fixedEdgeTime = 0.0; // the loop edge that stays put while resizing / Cmd+dragging
	double grabOffset = 0.0;    // mouse time minus loop start when a region move began

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RulerComponent)
};
