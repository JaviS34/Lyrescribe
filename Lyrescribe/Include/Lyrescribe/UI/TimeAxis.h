#pragma once

#include <juce_core/juce_core.h>

/**
 * Shared time <-> pixel mapping for anything drawn against the audio timeline
 * (waveform, playhead, ruler, and later loop handles). Everything that needs to
 * line up horizontally must go through these so that zooming (changing the
 * visible time range) moves all of them together.
 *
 * visible: the time range currently shown, in seconds.
 * pixels:  the horizontal pixel span that range is drawn into.
 */
namespace TimeAxis
{
	inline float timeToX(double seconds, juce::Range<double> visible, juce::Range<float> pixels)
	{
		if (visible.getLength() <= 0.0)
			return pixels.getStart();

		const double proportion = (seconds - visible.getStart()) / visible.getLength();
		return pixels.getStart() + static_cast<float>(proportion * pixels.getLength());
	}

	inline double xToTime(float x, juce::Range<double> visible, juce::Range<float> pixels)
	{
		if (pixels.getLength() <= 0.0f)
			return visible.getStart();

		const double proportion = (x - pixels.getStart()) / pixels.getLength();
		return visible.getStart() + proportion * visible.getLength();
	}
}
