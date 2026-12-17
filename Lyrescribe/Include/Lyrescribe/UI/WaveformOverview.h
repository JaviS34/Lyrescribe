#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "Audio/WaveformPeaks.h"
#include "Playback/AppController.h"
#include "State/AppState.h"

/**
 * Whole-file overview strip below the waveform that doubles as a scrollbar for zoom
 * (in the spirit of Transcribe!'s overview).
 *
 * Shows the entire file in miniature with the loop region and playhead, and highlights the
 * window currently visible in the main waveform. Interaction:
 *   - drag the window            -> scroll
 *   - drag a window edge         -> zoom (resize the visible range)
 *   - click outside the window   -> centre the view there (and keep dragging to scroll)
 *   - double-click               -> zoom to fit the whole file
 *   - mouse wheel / trackpad     -> forwarded to WaveformDisplay (scroll / Cmd+zoom)
 *
 * WaveformDisplay owns the visible range: it pushes it here with setVisibleRange(), and this
 * component asks for changes through onVisibleRangeRequested (WaveformDisplay applies limits).
 */
class WaveformOverview : public juce::Component {
public:
	WaveformOverview(AppState& state, AppController& controller, const WaveformPeaks& peaks);

	std::function<void(juce::Range<double>)> onVisibleRangeRequested;

	void setVisibleRange(juce::Range<double> newRange);
	bool isDragging() const { return dragMode != DragMode::none; }

	void paint(juce::Graphics& g) override;
	void mouseMove(const juce::MouseEvent& e) override;
	void mouseExit(const juce::MouseEvent& e) override;
	void mouseDown(const juce::MouseEvent& e) override;
	void mouseDrag(const juce::MouseEvent& e) override;
	void mouseUp(const juce::MouseEvent& e) override;
	void mouseDoubleClick(const juce::MouseEvent& e) override;

private:
	enum class DragMode { none, moving, resizingStart, resizingEnd };

	// Half-pixel inset on the sides/bottom so 1px borders are crisp; the top starts half a pixel
	// *above* the component so the top border falls outside it - the waveform's bottom border
	// is the divider (mirror of RulerComponent::getBox()).
	juce::Rectangle<float> getBox() const {
		return { 0.5f, -0.5f, static_cast<float>(getWidth()) - 1.0f, static_cast<float>(getHeight()) };
	}
	/** The strip's outline: square top (joined to the waveform), rounded bottom corners. */
	juce::Path getOutline() const;
	juce::Range<float> getPlotPixels() const;
	juce::Range<double> getFileRange() const { return { 0.0, appState.getLoadedFileLengthSeconds() }; }
	bool canInteract() const;

	float timeToX(double seconds) const;
	double xToTime(float x) const;
	DragMode hitTestWindow(float x) const;
	void request(juce::Range<double> range);

	AppState& appState;
	AppController& appController;
	const WaveformPeaks& peaks;
	ThemeSettings themeSettings;

	juce::Range<double> visibleRange;
	DragMode dragMode = DragMode::none;
	double grabOffset = 0.0; // mouse time minus window start when a move began

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformOverview)
};
