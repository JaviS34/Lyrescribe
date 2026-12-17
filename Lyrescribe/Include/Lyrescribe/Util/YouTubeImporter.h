#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <functional>
#include <memory>

/**
 * Downloads the audio of a YouTube (or other yt-dlp supported) link into a cache folder, so it can be
 * opened like any other file. Runs yt-dlp as a child process on its own thread.
 *
 * yt-dlp is *managed by the app*: the official standalone release binary is downloaded on first use
 * into Application Support/Lyrescribe/yt-dlp and kept current with its own self-updater (`yt-dlp -U`):
 *  - before a download, when the last update check is older than YTDLP_UPDATE_CHECK_HOURS;
 *  - automatically, then retried once, whenever a download fails (YouTube changes are the usual
 *    reason it stops working, and the fix is normally a yt-dlp release);
 *  - on demand ("Check for update" in the window).
 * Setting the LYRE_YTDLP environment variable to an executable uses that instead (it is then not
 * updated by the app).
 *
 * The audio format is AAC (.m4a) when the site offers it (YouTube does), which the OS decoders read
 * directly, so ffmpeg isn't needed. YouTube currently also needs a JavaScript runtime for yt-dlp: deno
 * is found in the usual install locations and passed explicitly (an app launched from the Finder
 * doesn't get the shell's PATH).
 *
 * Cache: <Caches>/Lyrescribe/YouTube/<video id>/<title>.<ext>. A link whose video is already cached
 * opens instantly without running yt-dlp.
 *
 * Threads: every public call is message-thread only; callbacks arrive on the message thread.
 */
class YouTubeImporter : private juce::Thread {
public:
	struct Result {
		juce::File file;     // the downloaded (or cached) audio; empty on failure
		juce::String error;  // why it failed (empty on success or cancel)
		bool cancelled = false;
	};

	YouTubeImporter();
	~YouTubeImporter() override;

	/** Starts downloading `url`'s audio; false if already busy or the link is empty. */
	bool importUrl(const juce::String& url);
	/** Installs yt-dlp if missing, then runs its self-update. False if busy. */
	bool updateTool();
	void cancel();
	bool isBusy() const { return isThreadRunning(); }

	juce::String getStatus() const;
	double getProgress() const;        // 0..1, or -1 while indeterminate
	juce::String getToolVersion() const; // empty until known (not installed / not yet checked)

	std::function<void(const Result&)> onFinished; // import jobs only

	static juce::File getCacheDirectory();
	static juce::File getManagedToolFile();
	/** The YouTube video id in a link (watch?v=, youtu.be/, shorts/, embed/, live/), or empty. */
	static juce::String extractVideoId(const juce::String& url);
	/** The cached audio for a video id, or a non-existent file. */
	static juce::File findCached(const juce::String& videoId);
	/** Deletes every cached download (not the current file if it's open: the OS keeps it readable). */
	static void clearCache();
	/** Total size of the cache, in bytes. */
	static juce::int64 getCacheSize();

private:
	enum class Job { importAudio, update };

	void run() override;
	void runImport();
	bool ensureTool();
	bool runSelfUpdate();
	bool downloadTool();
	void refreshVersion();
	bool updateCheckDue() const;
	void noteUpdateChecked() const;
	juce::File getTool() const;
	juce::StringArray jsRuntimeArgs() const;
	/** Runs the tool; each output line goes to `onLine`. Returns the exit code, or -1 if it couldn't
	    start or was cancelled. The last lines are kept in `lastOutput` for error messages. */
	int runTool(const juce::StringArray& args, const std::function<void(const juce::String&)>& onLine);
	juce::String describeFailure() const;
	void setStatus(const juce::String& text, double progress);
	void finish(Result result);

	Job job = Job::importAudio;
	juce::String url;
	juce::StringArray lastOutput;

	mutable juce::CriticalSection lock; // guards the fields below
	juce::String status;
	double progress = -1.0;
	juce::String toolVersion;
	juce::ChildProcess* runningProcess = nullptr; // so cancel() can stop a quiet yt-dlp at once

	// Callbacks posted to the message thread check this, so none runs after destruction.
	std::shared_ptr<bool> alive = std::make_shared<bool>(true);

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YouTubeImporter)
};
