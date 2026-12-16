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
}
