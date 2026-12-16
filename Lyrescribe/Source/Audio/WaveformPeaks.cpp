#include "Audio/WaveformPeaks.h"

class WaveformPeaks::Builder : public juce::Thread {
public:
	Builder(WaveformPeaks& ownerIn, std::unique_ptr<juce::AudioFormatReader> readerIn)
		: juce::Thread("WaveformPeaks builder"), owner(ownerIn), reader(std::move(readerIn)) {}

	~Builder() override { stopThread(4000); }

	void run() override {
		owner.build(*this, *reader);
		reader.reset(); // done reading: release the file handle now rather than on the next load/clear
	}

private:
	WaveformPeaks& owner;
	std::unique_ptr<juce::AudioFormatReader> reader;
};

WaveformPeaks::WaveformPeaks(juce::AudioFormatManager& formatManagerIn) : formatManager(formatManagerIn) {}

WaveformPeaks::~WaveformPeaks() {
	builder.reset(); // stop the thread before the data it writes goes away
}

void WaveformPeaks::clear() {
	builder.reset();
	for (auto& level : levels)
		level = {};
	numChannels = 0;
	sampleRate = 0.0;
	totalSamples = 0;
	baseBinsReady.store(0, std::memory_order_release);
	sendChangeMessage();
}

bool WaveformPeaks::loadFile(const juce::File& file) {
	clear();

	std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
	if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
		return false;

	numChannels = static_cast<int>(reader->numChannels);
	sampleRate = reader->sampleRate;
	totalSamples = reader->lengthInSamples;

	int samplesPerBin = baseSamplesPerBin;
	for (auto& level : levels) {
		level.samplesPerBin = samplesPerBin;
		level.numBins = (totalSamples + samplesPerBin - 1) / samplesPerBin;
		const auto size = static_cast<size_t>(level.numBins * numChannels);
		level.mins.assign(size, 0.0f);
		level.maxs.assign(size, 0.0f);
		samplesPerBin *= levelFactor;
	}

	builder = std::make_unique<Builder>(*this, std::move(reader));
	builder->startThread(juce::Thread::Priority::low);
	return true;
}

bool WaveformPeaks::isFullyLoaded() const {
	return totalSamples > 0 && baseBinsReady.load(std::memory_order_acquire) == levels[0].numBins;
}

juce::int64 WaveformPeaks::readyBins(int level) const {
	const auto base = baseBinsReady.load(std::memory_order_acquire);
	if (base == levels[0].numBins)
		return levels[static_cast<size_t>(level)].numBins; // everything, including partial tail bins
	// A coarser bin is only complete once all of the base bins under it are.
	return base / (levels[static_cast<size_t>(level)].samplesPerBin / baseSamplesPerBin);
}

void WaveformPeaks::build(juce::Thread& thread, juce::AudioFormatReader& reader) {
	constexpr int binsPerBlock = 4096;
	constexpr int blockSamples = binsPerBlock * baseSamplesPerBin;
	juce::AudioBuffer<float> buffer(numChannels, blockSamples);

	// Bins written so far per level (the last one may still be partial).
	std::array<juce::int64, numLevels> computed{};

	for (juce::int64 pos = 0; pos < totalSamples; pos += blockSamples) {
		if (thread.threadShouldExit())
			return;

		const int numSamples = static_cast<int>(juce::jmin<juce::int64>(blockSamples, totalSamples - pos));
		buffer.clear();
		reader.read(&buffer, 0, numSamples, pos, true, true);

		// Level 0: min/max of each run of baseSamplesPerBin samples.
		auto& base = levels[0];
		const juce::int64 firstBin = pos / baseSamplesPerBin;
		const int binsInBlock = (numSamples + baseSamplesPerBin - 1) / baseSamplesPerBin;
		for (int ch = 0; ch < numChannels; ++ch) {
			const float* samples = buffer.getReadPointer(ch);
			for (int b = 0; b < binsInBlock; ++b) {
				const int start = b * baseSamplesPerBin;
				const int count = juce::jmin(baseSamplesPerBin, numSamples - start);
				const auto range = juce::FloatVectorOperations::findMinAndMax(samples + start, count);
				const auto index = static_cast<size_t>(ch * base.numBins + firstBin + b);
				base.mins[index] = range.getStart();
				base.maxs[index] = range.getEnd();
			}
		}
		computed[0] = firstBin + binsInBlock;

		// Coarser levels: recompute every parent touched by this block from its children.
		juce::int64 childStart = firstBin;
		for (size_t l = 1; l < levels.size(); ++l) {
			auto& parent = levels[l];
			const auto& child = levels[l - 1];
			const juce::int64 parentStart = childStart / levelFactor;
			computed[l] = (computed[l - 1] + levelFactor - 1) / levelFactor;

			for (int ch = 0; ch < numChannels; ++ch) {
				for (juce::int64 p = parentStart; p < computed[l]; ++p) {
					const juce::int64 c0 = p * levelFactor;
					const juce::int64 c1 = juce::jmin(c0 + levelFactor, computed[l - 1]);
					float mn = child.mins[static_cast<size_t>(ch * child.numBins + c0)];
					float mx = child.maxs[static_cast<size_t>(ch * child.numBins + c0)];
					for (juce::int64 c = c0 + 1; c < c1; ++c) {
						mn = juce::jmin(mn, child.mins[static_cast<size_t>(ch * child.numBins + c)]);
						mx = juce::jmax(mx, child.maxs[static_cast<size_t>(ch * child.numBins + c)]);
					}
					parent.mins[static_cast<size_t>(ch * parent.numBins + p)] = mn;
					parent.maxs[static_cast<size_t>(ch * parent.numBins + p)] = mx;
				}
			}
			childStart = parentStart;
		}

		baseBinsReady.store(computed[0], std::memory_order_release);
		sendChangeMessage(); // async; coalesced on the message thread
	}
}

bool WaveformPeaks::getMinMax(int channel, double startSeconds, double endSeconds, float& minOut, float& maxOut) const {
	if (totalSamples <= 0 || channel >= numChannels)
		return false;

	const double startSample = juce::jmax(0.0, startSeconds * sampleRate);
	const double endSample = juce::jmin(static_cast<double>(totalSamples), endSeconds * sampleRate);
	if (endSample <= startSample)
		return false;

	// Coarsest level whose bins are no wider than the span: at most ~levelFactor+1 bins to read.
	const double span = endSample - startSample;
	int levelIndex = 0;
	while (levelIndex + 1 < numLevels && levels[static_cast<size_t>(levelIndex + 1)].samplesPerBin <= span)
		++levelIndex;

	const auto& level = levels[static_cast<size_t>(levelIndex)];
	const auto first = static_cast<juce::int64>(startSample / level.samplesPerBin);
	const auto last = juce::jmin(readyBins(levelIndex),
	                             static_cast<juce::int64>(std::ceil(endSample / level.samplesPerBin)));
	if (first >= last)
		return false;

	const int firstChannel = channel < 0 ? 0 : channel;
	const int endChannel = channel < 0 ? numChannels : channel + 1;
	float mn = std::numeric_limits<float>::max();
	float mx = std::numeric_limits<float>::lowest();
	for (int ch = firstChannel; ch < endChannel; ++ch) {
		const auto offset = static_cast<size_t>(ch * level.numBins);
		for (auto b = first; b < last; ++b) {
			mn = juce::jmin(mn, level.mins[offset + static_cast<size_t>(b)]);
			mx = juce::jmax(mx, level.maxs[offset + static_cast<size_t>(b)]);
		}
	}
	minOut = mn;
	maxOut = mx;
	return true;
}
