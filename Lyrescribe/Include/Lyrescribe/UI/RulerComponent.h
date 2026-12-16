#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "GLOBAL_CONSTANTS.h"
#include "State/AppState.h"
#include "UI/TimeAxis.h"
#include "Util/TimeFormat.h"

/**
 * Seconds-based timeline ruler drawn above the waveform.
 *
 * The ruler is a passive view: WaveformDisplay owns the visible time range and
 * pushes it here via setVisibleRange(), so zooming the waveform automatically
 * rescales the ruler. Tick spacing is picked from a table of "nice" steps
 * (10 ms .. 1 h) so labels never crowd, whatever the zoom level.
 *
 * Horizontal layout contract: the ruler is given the same x/width as the
 * waveform component, and maps time into getPlotPixels(), which applies the
 * same border + inset as WaveformDisplay's plot area. Keep the two in sync.
 */
class RulerComponent : public juce::Component {
public:
	explicit RulerComponent(AppState& state) : themeSettings(state.getThemeSettings()) {
		themeSettings.onChange = [this] { repaint(); };
		// Clicks fall through to WaveformDisplay so clicking the ruler seeks.
		// Revisit when loop handles are added to the ruler.
		setInterceptsMouseClicks(false, false);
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
		const auto box = getLocalBounds().toFloat().reduced(LyreGlobals::BORDER_THICKNESS);

		g.setColour(themeSettings.getWaveformBackground());
		g.fillRoundedRectangle(box, LyreGlobals::WFM_CORNER_ROUNDNESS);

		if (!visibleRange.isEmpty())
			paintTicks(g, box);

		g.setColour(juce::Colours::black);
		g.drawRoundedRectangle(box, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);
	}

private:
	struct TickStep {
		double major;      // seconds between labelled ticks
		int minorDivisions; // unlabelled ticks per major step
	};

	// Ordered smallest -> largest; the first one whose labels have enough room wins.
	static constexpr TickStep tickSteps[] = {
		{ 0.01, 5 }, { 0.02, 4 }, { 0.05, 5 }, { 0.1, 5 }, { 0.2, 4 }, { 0.5, 5 },
		{ 1.0, 5 }, { 2.0, 4 }, { 5.0, 5 }, { 10.0, 5 }, { 15.0, 3 }, { 30.0, 3 },
		{ 60.0, 4 }, { 120.0, 4 }, { 300.0, 5 }, { 600.0, 5 }, { 900.0, 3 },
		{ 1800.0, 3 }, { 3600.0, 4 },
	};

	juce::Range<float> getPlotPixels(juce::Rectangle<float> box) const {
		const auto plot = box.reduced(LyreGlobals::WFM_PLOT_INSET_X, 0.0f);
		return { plot.getX(), plot.getRight() };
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

	void paintTicks(juce::Graphics& g, juce::Rectangle<float> box) const {
		const auto pixels = getPlotPixels(box);
		const double pixelsPerSecond = pixels.getLength() / visibleRange.getLength();
		if (pixelsPerSecond <= 0.0)
			return;

		const auto step = chooseStep(pixelsPerSecond);
		const double minor = step.major / step.minorDivisions;
		const bool drawMinor = minor * pixelsPerSecond >= LyreGlobals::RULER_MIN_TICK_SPACING;
		const int decimals = decimalsFor(step.major);

		const float bottom = box.getBottom();
		const float majorLength = box.getHeight() * 0.45f;
		const float minorLength = box.getHeight() * 0.2f;
		const auto textColour = themeSettings.getText();

		g.saveState();
		g.reduceClipRegion(box.toNearestInt());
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
				g.drawText(label, juce::Rectangle<float>{ labelX, box.getY(), labelWidth + 1.0f, box.getHeight() - majorLength },
				           juce::Justification::bottomLeft, false);
			}
		}

		g.restoreState();
	}

	juce::Range<double> visibleRange;
	ThemeSettings themeSettings;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RulerComponent)
};
