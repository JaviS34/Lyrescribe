#include "Util/TimeFormat.h"

namespace TimeFormat
{
	double parseTimeToSeconds(const juce::String& input)
	{
		juce::String s = input.trim();

		// --- Tokenize on ':' ---
		juce::StringArray tokens;
		tokens.addTokens(s, ":", "");

		// Remove empty tokens from things like leading/trailing colons
		for (int i = tokens.size() - 1; i >= 0; --i)
			if (tokens[i].trim().isEmpty())
				tokens.remove(i);

		if (tokens.isEmpty() || tokens.size() > 3)
			return -1.0;

		// Validate all tokens are numeric
		for (const auto& t : tokens)
			if (!t.trim().containsOnly("0123456789"))
				return -1.0;

		int minutes = 0, seconds = 0, millis = 0;

		// --- Interpret based on token count ---
		// 1 token:  treat as raw milliseconds          e.g. "5400"
		// 2 tokens: treat as seconds:millis            e.g. "10:960"
		// 3 tokens: treat as minutes:seconds:millis    e.g. "00:10:960"
		if (tokens.size() == 1) {
			millis = tokens[0].trim().getIntValue();
		} else if (tokens.size() == 2) {
			seconds = tokens[0].trim().getIntValue();
			millis = tokens[1].trim().getIntValue();
		} else // 3 tokens
		{
			minutes = tokens[0].trim().getIntValue();
			seconds = tokens[1].trim().getIntValue();
			millis = tokens[2].trim().getIntValue();
		}

		// --- Range validation ---
		if (seconds >= 60 || millis >= 1000)
			return -1.0;
		// minutes is unbounded — a long file could be 90+ minutes

		return static_cast<double>(minutes * 60 + seconds) + millis / 1000.0;
	}

	juce::String formatSecondsAsTimecode(double seconds)
	{
		const juce::RelativeTime position(seconds);
		// minutes are not wrapped: matches parseTimeToSeconds, which allows 60+ minutes
		auto minutes = static_cast<int>(position.inMinutes());
		auto secs    = static_cast<int>(position.inSeconds()) % 60;
		auto millis  = static_cast<int>(position.inMilliseconds()) % 1000;

		return juce::String::formatted("%02d:%02d:%03d", minutes, secs, millis);
	}
}
