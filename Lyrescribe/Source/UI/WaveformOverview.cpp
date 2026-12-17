#include "UI/WaveformOverview.h"

#include "GLOBAL_CONSTANTS.h"
#include "UI/TimeAxis.h"
#include "UI/WaveformRenderer.h"

WaveformOverview::WaveformOverview(AppState& state, AppController& controller, const WaveformPeaks& peaksIn)
	: appState(state), appController(controller), peaks(peaksIn), themeSettings(state.getThemeSettings()) {
	themeSettings.onChange = [this] { repaint(); };
}

void WaveformOverview::setVisibleRange(juce::Range<double> newRange) {
	if (newRange == visibleRange)
		return;
	visibleRange = newRange;
	repaint();
}

juce::Range<float> WaveformOverview::getPlotPixels() const {
	const auto plot = getBox().reduced(LyreGlobals::WFM_PLOT_INSET_X, 0.0f);
	return { plot.getX(), plot.getRight() };
}

bool WaveformOverview::canInteract() const {
	return appState.getFileLoadedFlag() && !visibleRange.isEmpty() && !getFileRange().isEmpty();
}

float WaveformOverview::timeToX(double seconds) const {
	return TimeAxis::timeToX(seconds, getFileRange(), getPlotPixels());
}

double WaveformOverview::xToTime(float x) const {
	return getFileRange().clipValue(TimeAxis::xToTime(x, getFileRange(), getPlotPixels()));
}

WaveformOverview::DragMode WaveformOverview::hitTestWindow(float x) const {
	const float x1 = timeToX(visibleRange.getStart());
	const float x2 = timeToX(visibleRange.getEnd());
	const float hit = LyreGlobals::OVERVIEW_EDGE_HIT_WIDTH;
	// Edges win over the body, but a very narrow window still needs to be movable.
	if (x2 - x1 > 3.0f * hit) {
		if (std::abs(x - x1) <= hit) return DragMode::resizingStart;
		if (std::abs(x - x2) <= hit) return DragMode::resizingEnd;
	}
	if (x >= x1 - 1.0f && x <= x2 + 1.0f)
		return DragMode::moving;
	return DragMode::none;
}

void WaveformOverview::request(juce::Range<double> range) {
	if (onVisibleRangeRequested)
		onVisibleRangeRequested(range);
}

//===================================Painting=====================================
juce::Path WaveformOverview::getOutline() const {
	const auto box = getBox();
	juce::Path outline;
	outline.addRoundedRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(),
	                            LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::WFM_CORNER_ROUNDNESS,
	                            false, false, true, true);
	return outline;
}

void WaveformOverview::paint(juce::Graphics& g) {
	const auto box = getBox();
	const auto outline = getOutline();
	g.setColour(themeSettings.getWaveformBackground());
	g.fillPath(outline);

	if (canInteract()) {
		g.saveState();
		g.reduceClipRegion(outline);

		const auto pixels = getPlotPixels();
		const auto plot = box.withX(pixels.getStart()).withWidth(pixels.getLength()).reduced(0.0f, 3.0f);

		// Loop region, behind the waveform like in the main view
		if (appController.hasLoopRegion()) {
			const auto loopColour = themeSettings.getLoopColour(appController.getLoopingFlag());
			g.setColour(loopColour.withMultipliedAlpha(0.3f));
			g.fillRect(juce::Rectangle<float>::leftTopRightBottom(timeToX(appController.getLoopStartPosition()), box.getY(),
			                                                     timeToX(appController.getLoopEndPosition()), box.getBottom()));
		}

		g.setColour(themeSettings.getWaveform().withMultipliedAlpha(0.75f));
		WaveformRenderer::drawPeaks(g, peaks, plot, getFileRange(), -1, 1.0f);

		// Dim what's outside the visible window, then outline the window itself
		const float x1 = timeToX(visibleRange.getStart());
		const float x2 = timeToX(visibleRange.getEnd());
		g.setColour(juce::Colours::black.withAlpha(0.45f));
		g.fillRect(juce::Rectangle<float>::leftTopRightBottom(box.getX(), box.getY(), x1, box.getBottom()));
		g.fillRect(juce::Rectangle<float>::leftTopRightBottom(x2, box.getY(), box.getRight(), box.getBottom()));

		const auto window = juce::Rectangle<float>::leftTopRightBottom(x1, box.getY() + 1.5f, juce::jmax(x2, x1 + 2.0f), box.getBottom() - 1.0f);
		g.setColour(themeSettings.getText().withAlpha(0.08f));
		g.fillRect(window);
		g.setColour(themeSettings.getText().withAlpha(0.7f));
		g.drawRoundedRectangle(window, 3.0f, 1.5f);

		// Last clicked position (same colour as in the main waveform)
		if (appController.getLastPlaybackPosition() >= 0.0) {
			g.setColour(themeSettings.getPlayhead().withHue(0.8f));
			g.fillRect(juce::Rectangle<float>(timeToX(appController.getLastPlaybackPosition()) - 0.75f, box.getY(), 1.5f, box.getHeight()));
		}

		// Playhead
		g.setColour(themeSettings.getPlayhead());
		g.fillRect(juce::Rectangle<float>(timeToX(appController.getVisualPlaybackPosition()) - 0.75f, box.getY(), 1.5f, box.getHeight()));

		g.restoreState();
	}

	g.setColour(juce::Colours::black);
	g.strokePath(outline, juce::PathStrokeType(LyreGlobals::BORDER_THICKNESS));
}

//===================================Mouse========================================
void WaveformOverview::mouseMove(const juce::MouseEvent& e) {
	if (!canInteract()) {
		setMouseCursor(juce::MouseCursor::NormalCursor);
		return;
	}
	switch (hitTestWindow(e.position.x)) {
		case DragMode::resizingStart:
		case DragMode::resizingEnd: setMouseCursor(juce::MouseCursor::LeftRightResizeCursor); break;
		case DragMode::moving:      setMouseCursor(juce::MouseCursor::DraggingHandCursor); break;
		case DragMode::none:        setMouseCursor(juce::MouseCursor::PointingHandCursor); break;
	}
}

void WaveformOverview::mouseExit(const juce::MouseEvent&) {
	setMouseCursor(juce::MouseCursor::NormalCursor);
}

void WaveformOverview::mouseDown(const juce::MouseEvent& e) {
	dragMode = DragMode::none;
	if (!canInteract() || !e.mods.isLeftButtonDown())
		return;

	const double t = xToTime(e.position.x);
	dragMode = hitTestWindow(e.position.x);
	if (dragMode == DragMode::none) {
		// Clicked outside the window: centre the view there and keep dragging from the centre.
		const double length = visibleRange.getLength();
		request(visibleRange.movedToStartAt(t - length * 0.5));
		grabOffset = length * 0.5;
		dragMode = DragMode::moving;
		return;
	}
	if (dragMode == DragMode::moving)
		grabOffset = t - visibleRange.getStart();
}

void WaveformOverview::mouseDrag(const juce::MouseEvent& e) {
	const double t = xToTime(e.position.x);
	switch (dragMode) {
		case DragMode::none:
			return;
		case DragMode::moving:
			request(visibleRange.movedToStartAt(t - grabOffset));
			return;
		case DragMode::resizingStart:
			request({ juce::jmin(t, visibleRange.getEnd()), visibleRange.getEnd() });
			return;
		case DragMode::resizingEnd:
			request({ visibleRange.getStart(), juce::jmax(t, visibleRange.getStart()) });
			return;
	}
}

void WaveformOverview::mouseUp(const juce::MouseEvent& e) {
	dragMode = DragMode::none;
	mouseMove(e);
}

void WaveformOverview::mouseDoubleClick(const juce::MouseEvent&) {
	if (canInteract())
		request(getFileRange());
}
