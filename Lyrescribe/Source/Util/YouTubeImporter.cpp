#include "Util/YouTubeImporter.h"
#include "GLOBAL_CONSTANTS.h"

namespace {
#if JUCE_MAC
constexpr const char* toolReleaseName = "yt-dlp_macos";
#elif JUCE_WINDOWS
constexpr const char* toolReleaseName = "yt-dlp.exe";
#else
constexpr const char* toolReleaseName = "yt-dlp_linux";
#endif

// AAC first (read by the OS decoders without ffmpeg), then other formats JUCE can open.
constexpr const char* formatSelector = "bestaudio[ext=m4a]/bestaudio[acodec^=mp4a]/bestaudio[ext=mp3]/best[ext=mp4]";

juce::File appSupportDirectory() {
	auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
	base = base.getChildFile("Application Support"); // JUCE returns ~/Library on the Mac
#endif
	return base.getChildFile("Lyrescribe");
}

bool isAudioFile(const juce::File& f) {
	return f.existsAsFile() && f.getSize() > 0 && f.hasFileExtension("m4a;mp3;mp4;aac;wav;flac;ogg");
}
}

YouTubeImporter::YouTubeImporter() : juce::Thread("YouTube import") {}

YouTubeImporter::~YouTubeImporter() {
	*alive = false;
	stopThread(10000); // runTool() kills the child process when asked to exit
}

//==============================================================================
// Paths and cache
juce::File YouTubeImporter::getCacheDirectory() {
#if JUCE_MAC
	return juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Caches/Lyrescribe/YouTube");
#else
	return appSupportDirectory().getChildFile("Cache/YouTube");
#endif
}

juce::File YouTubeImporter::getManagedToolFile() {
	return appSupportDirectory().getChildFile("yt-dlp").getChildFile(toolReleaseName);
}

juce::File YouTubeImporter::getTool() const {
	if (auto* overridePath = std::getenv("LYRE_YTDLP"); overridePath != nullptr && *overridePath != 0)
		return juce::File(overridePath);
	return getManagedToolFile();
}

juce::String YouTubeImporter::extractVideoId(const juce::String& link) {
	const auto text = link.trim();
	const auto idAfter = [&text](const juce::String& marker) -> juce::String {
		const int at = text.indexOf(marker);
		if (at < 0)
			return {};
		const auto id = text.substring(at + marker.length()).initialSectionContainingOnly(
			"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");
		return id.length() == 11 ? id : juce::String(); // YouTube ids are 11 characters
	};
	if (!text.containsIgnoreCase("youtu"))
		return {};
	for (const auto* marker : { "?v=", "&v=", "youtu.be/", "/shorts/", "/embed/", "/live/" })
		if (auto id = idAfter(marker); id.isNotEmpty())
			return id;
	return {};
}

juce::File YouTubeImporter::findCached(const juce::String& videoId) {
	if (videoId.isEmpty())
		return {};
	for (const auto& entry : juce::RangedDirectoryIterator(getCacheDirectory().getChildFile(videoId), false, "*", juce::File::findFiles))
		if (isAudioFile(entry.getFile()))
			return entry.getFile();
	return {};
}

void YouTubeImporter::clearCache() {
	getCacheDirectory().deleteRecursively();
}

juce::int64 YouTubeImporter::getCacheSize() {
	juce::int64 total = 0;
	for (const auto& entry : juce::RangedDirectoryIterator(getCacheDirectory(), true, "*", juce::File::findFiles))
		total += entry.getFileSize();
	return total;
}

//==============================================================================
// Message-thread API
bool YouTubeImporter::importUrl(const juce::String& link) {
	if (isBusy() || link.trim().isEmpty())
		return false;
	job = Job::importAudio;
	url = link.trim();
	setStatus("Starting...", -1.0);
	return startThread();
}

bool YouTubeImporter::updateTool() {
	if (isBusy())
		return false;
	job = Job::update;
	setStatus("Checking for a yt-dlp update...", -1.0);
	return startThread();
}

void YouTubeImporter::cancel() {
	signalThreadShouldExit();
	const juce::ScopedLock sl(lock);
	if (runningProcess != nullptr)
		runningProcess->kill(); // unblocks the worker's read
}

juce::String YouTubeImporter::getStatus() const { const juce::ScopedLock sl(lock); return status; }
double YouTubeImporter::getProgress() const { const juce::ScopedLock sl(lock); return progress; }
juce::String YouTubeImporter::getToolVersion() const { const juce::ScopedLock sl(lock); return toolVersion; }

void YouTubeImporter::setStatus(const juce::String& text, double newProgress) {
	const juce::ScopedLock sl(lock);
	status = text;
	progress = newProgress;
}

void YouTubeImporter::finish(Result result) {
	if (result.cancelled)
		setStatus("Cancelled.", 0.0);
	else if (result.error.isNotEmpty())
		setStatus(result.error, 0.0);
	else
		setStatus("Done: " + result.file.getFileNameWithoutExtension(), 1.0);
	juce::MessageManager::callAsync([this, token = alive, result] {
		if (*token && onFinished)
			onFinished(result);
	});
}

//==============================================================================
// Worker thread
void YouTubeImporter::run() {
	if (job == Job::update) {
		if (!ensureTool())
			return; // ensureTool() reported the problem
		if (runSelfUpdate())
			setStatus("yt-dlp " + getToolVersion() + " is installed and up to date.", 1.0);
		return;
	}
	runImport();
}

void YouTubeImporter::runImport() {
	// Already downloaded: open it straight away, no network needed.
	const auto videoId = extractVideoId(url);
	if (auto cached = findCached(videoId); cached.existsAsFile()) {
		finish({ cached, {}, false });
		return;
	}

	if (!ensureTool()) {
		finish({ {}, getStatus(), threadShouldExit() });
		return;
	}
	bool updated = false;
	if (updateCheckDue()) {
		runSelfUpdate(); // a failed check shouldn't block the download
		updated = true;
	}

	for (int attempt = 0; attempt < 2; ++attempt) {
		const auto outputTemplate = getCacheDirectory().getChildFile("%(id)s").getChildFile("%(title).120B.%(ext)s").getFullPathName();
		juce::StringArray args { "--no-playlist", "--newline", "--no-mtime", "--no-colors",
		                         "-f", formatSelector,
		                         "--progress-template", "download:[lyre] %(progress._percent_str)s",
		                         "--print", "after_move:[lyre-file] %(filepath)s",
		                         "--no-simulate",
		                         "-o", outputTemplate };
		args.addArray(jsRuntimeArgs());
		args.add("--");
		args.add(url);

		setStatus("Downloading audio...", -1.0);
		juce::File downloaded;
		const int exitCode = runTool(args, [this, &downloaded](const juce::String& line) {
			if (line.startsWith("[lyre-file] ")) {
				downloaded = juce::File(line.fromFirstOccurrenceOf("[lyre-file] ", false, false).trim());
			} else if (line.startsWith("[lyre]")) {
				const auto percent = line.fromFirstOccurrenceOf("[lyre]", false, false).upToFirstOccurrenceOf("%", false, false).trim();
				if (percent.containsAnyOf("0123456789"))
					setStatus("Downloading audio... " + percent + "%", juce::jlimit(0.0, 1.0, percent.getDoubleValue() / 100.0));
			}
		});
		if (threadShouldExit()) {
			finish({ {}, {}, true });
			return;
		}
		if (exitCode == 0 && isAudioFile(downloaded)) {
			finish({ downloaded, {}, false });
			return;
		}
		if (exitCode == 0 && downloaded == juce::File()) { // succeeded but didn't say where: look in the cache
			if (auto cached = findCached(videoId); cached.existsAsFile()) {
				finish({ cached, {}, false });
				return;
			}
		}
		// Failed: most often YouTube changed something and a newer yt-dlp fixes it. Update, retry once.
		if (attempt == 0 && !updated && getTool() == getManagedToolFile()) {
			const auto failure = describeFailure();
			setStatus("Download failed; checking for a yt-dlp update...", -1.0);
			const auto before = getToolVersion();
			updated = true;
			if (runSelfUpdate() && getToolVersion() != before)
				continue; // a new version: try again
			finish({ {}, failure, false });
			return;
		}
		finish({ {}, describeFailure(), false });
		return;
	}
}

bool YouTubeImporter::ensureTool() {
	const auto tool = getTool();
	if (tool.existsAsFile()) {
		if (getToolVersion().isEmpty())
			refreshVersion();
		return true;
	}
	if (tool != getManagedToolFile()) {
		setStatus("LYRE_YTDLP points to a missing file: " + tool.getFullPathName(), 0.0);
		return false;
	}
	return downloadTool();
}

bool YouTubeImporter::downloadTool() {
	// The official standalone build: one file, includes what YouTube needs, and can self-update.
	setStatus("Downloading yt-dlp (first use)...", -1.0);
	const juce::URL source(juce::String("https://github.com/yt-dlp/yt-dlp/releases/latest/download/") + toolReleaseName);
	auto stream = source.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
	                                           .withConnectionTimeoutMs(20000)
	                                           .withNumRedirectsToFollow(10));
	if (stream == nullptr) {
		setStatus("Couldn't download yt-dlp (no connection to github.com?).", 0.0);
		return false;
	}
	const auto target = getManagedToolFile();
	target.getParentDirectory().createDirectory();
	const auto partial = target.getSiblingFile(target.getFileName() + ".download");
	partial.deleteFile();
	{
		juce::FileOutputStream out(partial);
		if (!out.openedOk()) {
			setStatus("Couldn't write " + partial.getFullPathName(), 0.0);
			return false;
		}
		const auto total = stream->getTotalLength();
		juce::HeapBlock<char> buffer(65536);
		juce::int64 done = 0;
		while (!stream->isExhausted()) {
			if (threadShouldExit()) {
				out.flush();
				partial.deleteFile();
				setStatus("Cancelled.", 0.0);
				return false;
			}
			const int n = stream->read(buffer, 65536);
			if (n <= 0)
				break;
			out.write(buffer, static_cast<size_t>(n));
			done += n;
			if (total > 0)
				setStatus("Downloading yt-dlp (first use)... " + juce::String(juce::roundToInt(100.0 * done / total)) + "%", double(done) / double(total));
		}
		out.flush();
		if (done < 1000000) { // the real binary is tens of MB; anything tiny is an error page
			partial.deleteFile();
			setStatus("yt-dlp download failed (got " + juce::String(done) + " bytes).", 0.0);
			return false;
		}
	}
	target.deleteFile();
	if (!partial.moveFileTo(target) || !target.setExecutePermission(true)) {
		setStatus("Couldn't install yt-dlp at " + target.getFullPathName(), 0.0);
		return false;
	}
	refreshVersion();
	if (getToolVersion().isEmpty()) {
		setStatus("yt-dlp was downloaded but doesn't run: " + describeFailure(), 0.0);
		return false;
	}
	noteUpdateChecked(); // it's the latest release
	return true;
}

bool YouTubeImporter::runSelfUpdate() {
	if (getTool() != getManagedToolFile()) {
		refreshVersion();
		return true; // a user-provided yt-dlp is the user's to update
	}
	setStatus("Checking for a yt-dlp update...", -1.0);
	const int exitCode = runTool({ "-U" }, [](const juce::String&) {});
	if (threadShouldExit())
		return false;
	const auto failure = exitCode != 0 ? describeFailure() : juce::String(); // before refreshVersion() replaces the output
	refreshVersion();
	if (exitCode != 0) {
		setStatus("yt-dlp update check failed: " + failure, 0.0);
		return false;
	}
	noteUpdateChecked();
	return true;
}

void YouTubeImporter::refreshVersion() {
	juce::String version;
	if (runTool({ "--version" }, [&version](const juce::String& line) { if (line.trim().isNotEmpty()) version = line.trim(); }) != 0)
		version = {};
	const juce::ScopedLock sl(lock);
	toolVersion = version;
}

bool YouTubeImporter::updateCheckDue() const {
	const auto stamp = getManagedToolFile().getSiblingFile("last-update-check");
	if (!stamp.existsAsFile())
		return true;
	const auto age = juce::Time::getCurrentTime() - stamp.getLastModificationTime();
	return age.inHours() >= LyreGlobals::YTDLP_UPDATE_CHECK_HOURS;
}

void YouTubeImporter::noteUpdateChecked() const {
	const auto stamp = getManagedToolFile().getSiblingFile("last-update-check");
	stamp.replaceWithText(juce::Time::getCurrentTime().toISO8601(true));
}

juce::StringArray YouTubeImporter::jsRuntimeArgs() const {
	// YouTube needs a JavaScript runtime; the Finder doesn't give apps the shell's PATH, so look in
	// the usual install places and pass it explicitly. Without one yt-dlp still tries, with fewer formats.
	const auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
	for (const auto& [name, places] : std::initializer_list<std::pair<const char*, std::initializer_list<juce::File>>> {
	         { "deno", { juce::File("/opt/homebrew/bin/deno"), juce::File("/usr/local/bin/deno"), home.getChildFile(".deno/bin/deno") } },
	         { "node", { juce::File("/opt/homebrew/bin/node"), juce::File("/usr/local/bin/node"), juce::File("/usr/bin/node") } } }) {
		for (const auto& candidate : places)
			if (candidate.existsAsFile())
				return { "--js-runtimes", juce::String(name) + ":" + candidate.getFullPathName() };
	}
	return {};
}

int YouTubeImporter::runTool(const juce::StringArray& args, const std::function<void(const juce::String&)>& onLine) {
	lastOutput.clear();
	juce::StringArray command { getTool().getFullPathName() };
	command.addArray(args);
	juce::ChildProcess process;
	if (!process.start(command, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr)) {
		lastOutput.add("couldn't start " + getTool().getFullPathName());
		return -1;
	}
	{
		const juce::ScopedLock sl(lock);
		runningProcess = &process;
	}
	struct Unregister {
		YouTubeImporter& owner;
		~Unregister() { const juce::ScopedLock sl(owner.lock); owner.runningProcess = nullptr; }
	} unregister { *this };
	if (threadShouldExit()) // cancelled just before it was registered
		process.kill();

	juce::String pending;
	const auto takeLines = [&](bool flushAll) {
		// yt-dlp ends progress lines with \r or \n.
		for (;;) {
			const int end = pending.indexOfAnyOf("\r\n");
			if (end < 0)
				break;
			const auto line = pending.substring(0, end);
			pending = pending.substring(end + 1);
			if (line.trim().isEmpty())
				continue;
			onLine(line);
			lastOutput.add(line);
			if (lastOutput.size() > 30)
				lastOutput.remove(0);
		}
		if (flushAll && pending.trim().isNotEmpty()) {
			onLine(pending);
			lastOutput.add(pending);
			pending.clear();
		}
	};

	// One byte per read: JUCE's read waits until the whole request is filled (it's an fread), so a
	// bigger buffer would hold progress lines back until the end. The stream is buffered internally,
	// so this is cheap; it returns 0 only once the process has closed its output (exited or killed).
	juce::MemoryBlock line;
	char byte = 0;
	while (process.readProcessOutput(&byte, 1) == 1) {
		line.append(&byte, 1);
		if (byte == '\n' || byte == '\r') {
			pending += juce::String::fromUTF8(static_cast<const char*>(line.getData()), static_cast<int>(line.getSize()));
			line.reset();
			takeLines(false);
		}
	}
	if (line.getSize() > 0)
		pending += juce::String::fromUTF8(static_cast<const char*>(line.getData()), static_cast<int>(line.getSize()));
	process.waitForProcessToFinish(5000);
	if (threadShouldExit())
		return -1;
	takeLines(true);
	return static_cast<int>(process.getExitCode());
}

juce::String YouTubeImporter::describeFailure() const {
	// yt-dlp prints the reason on an "ERROR:" line; fall back to the last thing it said.
	juce::String reason;
	for (int i = lastOutput.size(); --i >= 0;)
		if (lastOutput[i].startsWith("ERROR:")) { reason = lastOutput[i].fromFirstOccurrenceOf("ERROR:", false, false).trim(); break; }
	if (reason.isEmpty() && !lastOutput.isEmpty())
		reason = lastOutput[lastOutput.size() - 1].trim();
	if (reason.isEmpty())
		reason = "yt-dlp failed without saying why";
	const bool mentionsJs = reason.containsIgnoreCase("javascript") || reason.containsIgnoreCase("js runtime")
	                     || lastOutput.joinIntoString(" ").containsIgnoreCase("JavaScript runtime");
	if (mentionsJs && jsRuntimeArgs().isEmpty())
		reason << "\nYouTube needs a JavaScript runtime for yt-dlp: install deno (brew install deno).";
	return reason;
}
