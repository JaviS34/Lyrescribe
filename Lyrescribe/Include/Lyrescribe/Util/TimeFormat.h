#pragma once
#include <juce_core/juce_core.h>

namespace TimeFormat
{
	/**
	 * Parses a user-entered time string into seconds.
	 * Accepts 1-3 ':'-separated numeric tokens:
	 *   1 token:  milliseconds          e.g. "5400"       -> 5.4
	 *   2 tokens: seconds:milliseconds  e.g. "10:960"      -> 10.96
	 *   3 tokens: minutes:seconds:ms    e.g. "00:10:960"   -> 10.96
	 * @return The parsed time in seconds, or -1.0 on parse failure.
	 */
	double parseTimeToSeconds(const juce::String& input);

	/** Formats a duration in seconds as "mm:ss:mmm". */
	juce::String formatSecondsAsTimecode(double seconds);

	// Clock-style label: "m:ss", or "h:mm:ss" from one hour, plus `decimals` (0-3)
	// fractional digits, e.g. formatClock(75.5, 1) == "1:15.5". Used by the ruler.
	juce::String formatClock(double seconds, int decimals);
}
