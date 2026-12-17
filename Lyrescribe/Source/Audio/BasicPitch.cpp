#include "Audio/BasicPitch.h"

#include "LyrescribeBinaryData.h"

#include <algorithm>
#include <array>
#include <cmath>

#if defined(LYRESCRIBE_ORT_LIBRARY_NAME)
 #include <onnxruntime_c_api.h>
#endif

//==============================================================================
// ONNX Runtime, reached only through its C API table (OrtGetApiBase is the one symbol we look up).
struct BasicPitch::Runtime {
#if defined(LYRESCRIBE_ORT_LIBRARY_NAME)
	juce::DynamicLibrary library;
	const OrtApi* api = nullptr;
	OrtEnv* env = nullptr;
	OrtSession* session = nullptr;
	OrtMemoryInfo* memoryInfo = nullptr;

	~Runtime() {
		if (api != nullptr) {
			if (memoryInfo != nullptr) api->ReleaseMemoryInfo(memoryInfo);
			if (session != nullptr) api->ReleaseSession(session);
			if (env != nullptr) api->ReleaseEnv(env);
		}
		// `library` closes after this body, once every handle is gone.
	}

	/** Turns an OrtStatus into an error string (and frees it). True = success. */
	bool ok(OrtStatus* s, juce::String& error) const {
		if (s == nullptr)
			return true;
		error = juce::String(api->GetErrorMessage(s));
		api->ReleaseStatus(s);
		return false;
	}
#endif
};

//==============================================================================
BasicPitch::BasicPitch(juce::AudioFormatManager& fm) : juce::Thread("Basic Pitch"), formatManager(fm) {}

BasicPitch::~BasicPitch() {
	stopThread(10000);
	runtime.reset();
}

void BasicPitch::loadFile(const juce::File& file) {
	clear();
	pendingFile = file;
	status.store(Status::running, std::memory_order_release);
	startThread(juce::Thread::Priority::low);
}

void BasicPitch::clear() {
	stopThread(10000); // the pass checks threadShouldExit() between windows
	const auto previous = status.load(std::memory_order_acquire);
	posteriorgram.clear();
	posteriorgram.shrink_to_fit();
	numFrames = 0;
	progress.store(0.0f, std::memory_order_relaxed);
	// "unavailable" is a property of the machine, not of the file: keep reporting it.
	status.store(previous == Status::unavailable ? Status::unavailable : Status::idle, std::memory_order_release);
}

juce::String BasicPitch::getErrorMessage() const {
	const juce::ScopedLock lock(errorLock);
	return errorMessage;
}

void BasicPitch::fail(Status newStatus, const juce::String& message) {
	{
		const juce::ScopedLock lock(errorLock);
		errorMessage = message;
	}
	DBG("Basic Pitch: " << message);
	status.store(newStatus, std::memory_order_release);
}

//==============================================================================
double BasicPitch::frameToSeconds(int frame) {
	const int window = frame / keptFramesPerWindow, k = frame % keptFramesPerWindow;
	// Kept frame k of window w is model frame k+15, centred at padded sample w*hop + (k+15)*256; the
	// 3840 prepended zeros are exactly 15 frames, so that is original sample w*hop + k*256.
	return (static_cast<double>(window) * hopSamples + static_cast<double>(k) * fftHop) / sampleRate;
}

double BasicPitch::secondsToFrame(double seconds) {
	const double s = juce::jmax(0.0, seconds) * sampleRate;
	const double window = std::floor(s / hopSamples);
	const double k = juce::jmin((s - window * hopSamples) / fftHop, keptFramesPerWindow - 1.0e-3);
	return window * keptFramesPerWindow + k;
}

bool BasicPitch::getActivations(double timeSeconds, float* out88) const {
	if (getStatus() != Status::ready || numFrames <= 0)
		return false;
	const double position = juce::jlimit(0.0, static_cast<double>(numFrames - 1), secondsToFrame(timeSeconds));
	const int f0 = static_cast<int>(position);
	const int f1 = juce::jmin(f0 + 1, numFrames - 1);
	const auto frac = static_cast<float>(position - f0);
	const auto* a = posteriorgram.data() + static_cast<size_t>(f0) * numKeys;
	const auto* b = posteriorgram.data() + static_cast<size_t>(f1) * numKeys;
	constexpr float scale = 1.0f / 255.0f;
	for (size_t i = 0; i < static_cast<size_t>(numKeys); ++i)
		out88[i] = (a[i] + (static_cast<float>(b[i]) - a[i]) * frac) * scale;
	return true;
}

//==============================================================================
void BasicPitch::run() {
	juce::String error;
	if (!ensureRuntime(error)) {
		fail(Status::unavailable, error);
		return;
	}

	std::vector<std::uint8_t> result;
	int frames = 0;
	if (!infer(pendingFile, result, frames, error)) {
		if (!threadShouldExit())
			fail(Status::failed, error);
		return;
	}

	posteriorgram = std::move(result);
	numFrames = frames;
	progress.store(1.0f, std::memory_order_relaxed);
	status.store(Status::ready, std::memory_order_release); // publishes posteriorgram
}

bool BasicPitch::ensureRuntime(juce::String& error) {
#if defined(LYRESCRIBE_ORT_LIBRARY_NAME)
	if (runtime != nullptr && runtime->session != nullptr)
		return true;

	auto rt = std::make_unique<Runtime>();
	// Standalone app: <bundle>/Contents/MacOS/<exe> -> <bundle>/Contents/Frameworks/<lib>.
	const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
	const auto path = exe.getParentDirectory().getSiblingFile("Frameworks").getChildFile(LYRESCRIBE_ORT_LIBRARY_NAME);
	if (!path.existsAsFile() || !rt->library.open(path.getFullPathName())) {
		error = "ONNX Runtime not found next to the app (" + path.getFullPathName() + ")";
		return false;
	}
	using GetApiBase = const OrtApiBase* (*)();
	auto getApiBase = reinterpret_cast<GetApiBase>(rt->library.getFunction("OrtGetApiBase"));
	if (getApiBase == nullptr || (rt->api = getApiBase()->GetApi(ORT_API_VERSION)) == nullptr) {
		error = "ONNX Runtime library is not a compatible version";
		return false;
	}

	const OrtApi& api = *rt->api;
	if (!rt->ok(api.CreateEnv(ORT_LOGGING_LEVEL_WARNING, "Lyrescribe", &rt->env), error))
		return false;
	// ONNX Runtime ships Microsoft's telemetry component; nothing should leave the machine.
	juce::String ignored;
	rt->ok(api.DisableTelemetryEvents(rt->env), ignored);

	OrtSessionOptions* options = nullptr;
	if (!rt->ok(api.CreateSessionOptions(&options), error))
		return false;
	// Two threads: fast enough (a 4-minute song takes a few seconds) while leaving the audio and
	// UI threads alone.
	bool good = rt->ok(api.SetIntraOpNumThreads(options, 2), error)
	         && rt->ok(api.SetInterOpNumThreads(options, 1), error)
	         && rt->ok(api.SetSessionGraphOptimizationLevel(options, ORT_ENABLE_ALL), error)
	         && rt->ok(api.CreateSessionFromArray(rt->env, Lyrescribe::BinaryData::nmp_onnx,
	                                              static_cast<size_t>(Lyrescribe::BinaryData::nmp_onnxSize),
	                                              options, &rt->session), error)
	         && rt->ok(api.CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &rt->memoryInfo), error);
	api.ReleaseSessionOptions(options);
	if (!good)
		return false;

	runtime = std::move(rt);
	return true;
#else
	error = "This build has no ONNX Runtime (neural detection is macOS arm64 only for now)";
	return false;
#endif
}

namespace {
	/**
	 * Streams a file as 22050 Hz mono, a block at a time, so memory stays constant however long the
	 * file is. Anti-alias low-pass (two cascaded 2nd-order sections at 0.45 x the new rate; the
	 * interpolator itself doesn't band-limit) then windowed-sinc interpolation.
	 */
	class StreamingResampler {
	public:
		explicit StreamingResampler(juce::AudioFormatReader& r)
			: reader(r), ratio(r.sampleRate / BasicPitch::sampleRate),
			  expected(static_cast<juce::int64>(std::ceil(static_cast<double>(r.lengthInSamples) / ratio))),
			  channels(juce::jmax(1, static_cast<int>(r.numChannels))), block(channels, blockSize) {
			if (ratio > 1.01)
				for (auto& f : lowPass)
					f.setCoefficients(juce::IIRCoefficients::makeLowPass(r.sampleRate, 0.45 * BasicPitch::sampleRate, 0.7071));
			pending.reserve(blockSize * 2);
		}

		juce::int64 getLength() const { return expected; }
		float getProgress() const { return static_cast<float>(produced) / static_cast<float>(juce::jmax<juce::int64>(1, expected)); }

		/** Writes up to n samples; past the end of the file it writes zeros. */
		void pull(float* dest, int n) {
			int written = 0;
			while (written < n) {
				const auto remaining = expected - produced;
				if (remaining <= 0) {
					std::fill(dest + written, dest + n, 0.0f);
					return;
				}
				// Keep a margin so the interpolator never looks past what we have (unless at the end).
				const bool atEnd = readPosition >= reader.lengthInSamples;
				const double usable = static_cast<double>(pending.size()) - (atEnd ? 0.0 : 64.0);
				int count = juce::jmin(n - written, static_cast<int>(usable / ratio));
				count = static_cast<int>(juce::jmin<juce::int64>(count, remaining));
				if (count <= 0) {
					if (atEnd) { // flush the interpolator's look-ahead with silence
						if (flushed) { std::fill(dest + written, dest + n, 0.0f); produced = expected; return; }
						pending.resize(pending.size() + 256, 0.0f);
						flushed = true;
					} else {
						readBlock();
					}
					continue;
				}
				const int used = interpolator.process(ratio, pending.data(), dest + written, count);
				pending.erase(pending.begin(), pending.begin() + juce::jmin(used, static_cast<int>(pending.size())));
				written += count;
				produced += count;
			}
		}

	private:
		void readBlock() {
			const int n = static_cast<int>(juce::jmin<juce::int64>(blockSize, reader.lengthInSamples - readPosition));
			reader.read(&block, 0, n, readPosition, true, true);
			readPosition += n;
			const size_t start = pending.size();
			pending.resize(start + static_cast<size_t>(n));
			float* mono = pending.data() + start;
			juce::FloatVectorOperations::copy(mono, block.getReadPointer(0), n);
			for (int c = 1; c < channels; ++c)
				juce::FloatVectorOperations::add(mono, block.getReadPointer(c), n);
			if (channels > 1)
				juce::FloatVectorOperations::multiply(mono, 1.0f / static_cast<float>(channels), n);
			if (ratio > 1.01)
				for (auto& f : lowPass)
					f.processSamples(mono, n);
		}

		static constexpr int blockSize = 1 << 15;
		juce::AudioFormatReader& reader;
		const double ratio;
		const juce::int64 expected;
		const int channels;
		juce::AudioBuffer<float> block;
		std::array<juce::IIRFilter, 2> lowPass;
		juce::WindowedSincInterpolator interpolator;
		std::vector<float> pending; // source-rate samples not yet consumed
		juce::int64 readPosition = 0, produced = 0;
		bool flushed = false;
	};
}

bool BasicPitch::infer(const juce::File& file, std::vector<std::uint8_t>& result, int& frames, juce::String& error) {
#if defined(LYRESCRIBE_ORT_LIBRARY_NAME)
	std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
	if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0) {
		error = "Could not read " + file.getFileName();
		return false;
	}
	StreamingResampler audio(*reader);

	const OrtApi& api = *runtime->api;
	const auto originalLength = audio.getLength();
	const auto paddedLength = originalLength + overlapSamples / 2;
	const auto numWindows = static_cast<size_t>((paddedLength + hopSamples - 1) / hopSamples);
	frames = static_cast<int>(static_cast<double>(originalLength) / hopSamples * keptFramesPerWindow);
	result.assign(numWindows * keptFramesPerWindow * numKeys, 0);

	// `window` always holds padded samples [w*hop, w*hop + 43844); padded = 3840 zeros + audio.
	std::vector<float> window(windowSamples, 0.0f);
	audio.pull(window.data() + overlapSamples / 2, windowSamples - overlapSamples / 2);

	const int64_t shape[] = { 1, windowSamples, 1 };
	const char* inputNames[] = { "serving_default_input_2:0" };
	const char* outputNames[] = { "StatefulPartitionedCall:1" }; // the "note" posteriorgram [1,172,88]

	for (size_t w = 0; w < numWindows; ++w) {
		if (threadShouldExit())
			return false;
		if (w > 0) { // slide by one hop and pull the new audio
			std::copy(window.begin() + hopSamples, window.end(), window.begin());
			audio.pull(window.data() + (windowSamples - hopSamples), hopSamples);
		}

		OrtValue* input = nullptr;
		OrtValue* output = nullptr;
		if (!runtime->ok(api.CreateTensorWithDataAsOrtValue(runtime->memoryInfo, window.data(), window.size() * sizeof(float),
		                                                    shape, 3, ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, &input), error))
			return false;
		const bool ran = runtime->ok(api.Run(runtime->session, nullptr, inputNames, &input, 1, outputNames, 1, &output), error);
		api.ReleaseValue(input);
		if (!ran)
			return false;

		float* data = nullptr;
		OrtTensorTypeAndShapeInfo* info = nullptr;
		size_t elements = 0;
		bool good = runtime->ok(api.GetTensorMutableData(output, reinterpret_cast<void**>(&data)), error)
		         && runtime->ok(api.GetTensorTypeAndShape(output, &info), error)
		         && runtime->ok(api.GetTensorShapeElementCount(info, &elements), error);
		if (info != nullptr)
			api.ReleaseTensorTypeAndShapeInfo(info);
		if (good && elements != static_cast<size_t>(framesPerWindow * numKeys)) {
			error = "Unexpected model output size " + juce::String(static_cast<juce::int64>(elements));
			good = false;
		}
		if (good) {
			// Keep the middle 142 frames (drop 15 each side), as in unwrap_output(); store as 8-bit.
			const float* kept = data + static_cast<size_t>(overlapFrames / 2) * numKeys;
			auto* dest = result.data() + w * keptFramesPerWindow * numKeys;
			for (size_t i = 0; i < static_cast<size_t>(keptFramesPerWindow * numKeys); ++i)
				dest[i] = static_cast<std::uint8_t>(juce::jlimit(0, 255, juce::roundToInt(kept[i] * 255.0f)));
		}
		api.ReleaseValue(output);
		if (!good)
			return false;
		progress.store(static_cast<float>(w + 1) / static_cast<float>(numWindows), std::memory_order_relaxed);
	}

	frames = juce::jmin(frames, static_cast<int>(numWindows * keptFramesPerWindow));
	result.resize(static_cast<size_t>(frames) * numKeys);
	result.shrink_to_fit();
	return frames > 0;
#else
	juce::ignoreUnused(file, result, frames);
	error = "No ONNX Runtime";
	return false;
#endif
}
