#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

/**
 * Multi-resolution min/max peak data for the loaded file, used to draw the waveform at any zoom.
 *
 * Replaces juce::AudioThumbnail, whose fixed resolution (1024 samples per point here) turned
 * blocky once zoomed past ~35 s across the screen. Here level 0 holds one min/max pair per
 * `baseSamplesPerBin` samples and each further level is `levelFactor` times coarser, so a
 * query for any time span reads at most a handful of bins from the finest suitable level.
 *
 * Memory: ~(2 floats * channels * samples / 16) * 4/3, e.g. ~17 MB for 5 min of 44.1 kHz stereo.
 * The finest detail is 16 samples (~0.36 ms at 44.1 kHz); sample-level drawing would need raw reads.
 *
 * Built on a background thread from its own AudioFormatReader. Readers can query while it's
 * building: only fully computed bins are returned. Broadcasts a change message as data arrives.
 * loadFile()/clear() and all queries are meant for the message thread.
 */
class WaveformPeaks : public juce::ChangeBroadcaster {
public:
	static constexpr int baseSamplesPerBin = 16;
	static constexpr int levelFactor = 4;
	static constexpr int numLevels = 7; // 16 .. 65536 samples per bin

	explicit WaveformPeaks(juce::AudioFormatManager& formatManagerIn);
	~WaveformPeaks() override;

	/** Starts building peaks for `file` in the background. Returns false if it can't be read. */
	bool loadFile(const juce::File& file);
	void clear();

	int getNumChannels() const { return numChannels; }
	double getSampleRate() const { return sampleRate; }
	double getLengthSeconds() const { return sampleRate > 0.0 ? static_cast<double>(totalSamples) / sampleRate : 0.0; }
	bool isFullyLoaded() const;

	/** Shortest time span that still has distinct detail across `pixels` columns (the zoom limit). */
	double getFinestSecondsPerPixel() const { return sampleRate > 0.0 ? baseSamplesPerBin / sampleRate : 0.0; }

	/**
	 * Min/max sample value in [startSeconds, endSeconds) for `channel` (or every channel when
	 * channel < 0). Returns false if that span isn't loaded yet or lies outside the file.
	 */
	bool getMinMax(int channel, double startSeconds, double endSeconds, float& minOut, float& maxOut) const;

private:
	struct Level {
		int samplesPerBin = 0;
		juce::int64 numBins = 0;
		std::vector<float> mins, maxs; // index: channel * numBins + bin
	};

	class Builder;
	void build(juce::Thread& thread, juce::AudioFormatReader& reader);
	juce::int64 readyBins(int level) const;

	juce::AudioFormatManager& formatManager;
	std::array<Level, numLevels> levels;
	int numChannels = 0;
	double sampleRate = 0.0;
	juce::int64 totalSamples = 0;

	// Level-0 bins fully written (and all coarser bins derived from them). Written by the
	// builder with release semantics after the data, read by queries with acquire.
	std::atomic<juce::int64> baseBinsReady{ 0 };

	std::unique_ptr<Builder> builder;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformPeaks)
};
