#pragma once

#include <juce_graphics/juce_graphics.h>

#include "Audio/WaveformPeaks.h"

/**
 * Draws peak data as one min/max column per physical pixel. Shared by the main waveform and the
 * overview strip. Column x maps to time exactly like TimeAxis does for the same area, so
 * the drawing lines up with the ruler, playhead and mouse mapping.
 */
namespace WaveformRenderer
{
	/** channel < 0 draws all channels combined (used by the overview). */
	inline void drawPeaks(juce::Graphics& g, const WaveformPeaks& peaks, juce::Rectangle<float> area,
	                      juce::Range<double> visible, int channel, float verticalZoom)
	{
		if (visible.isEmpty() || area.isEmpty())
			return;

		const float midY = area.getCentreY();
		const float halfHeight = area.getHeight() * 0.5f * verticalZoom;

		// One column per *physical* pixel, so Retina/HiDPI screens get full detail.
		const float scale = juce::jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
		const float columnWidth = 1.0f / scale;
		const int numColumns = static_cast<int>(std::ceil(area.getWidth() * scale));
		const double secondsPerColumn = visible.getLength() / (area.getWidth() * scale);

		juce::RectangleList<float> columns;
		columns.ensureStorageAllocated(numColumns);

		for (int i = 0; i < numColumns; ++i) {
			const double t0 = visible.getStart() + i * secondsPerColumn;
			float mn = 0.0f, mx = 0.0f;
			if (!peaks.getMinMax(channel, t0, t0 + secondsPerColumn, mn, mx))
				continue;
			const float top = midY - juce::jlimit(-1.0f, 1.0f, mx) * halfHeight;
			const float bottom = midY - juce::jlimit(-1.0f, 1.0f, mn) * halfHeight;
			columns.addWithoutMerging({ area.getX() + static_cast<float>(i) * columnWidth, top,
			                            columnWidth, juce::jmax(columnWidth, bottom - top) });
		}
		g.fillRectList(columns);
	}
}
