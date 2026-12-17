#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "Playback/AppController.h"
#include "State/AppState.h"
#include "Util/YouTubeImporter.h"

/**
 * File > Open from YouTube...: paste a link, the audio is downloaded into the cache and opened like
 * a normal file. The footer shows the managed yt-dlp's version, a manual update check, and the cache
 * (reveal / clear).
 */
class YouTubeImportComponent : public juce::Component, private juce::Timer {
public:
	YouTubeImportComponent(AppController& controller, YouTubeImporter& yt) : appController(controller), importer(yt) {
		prompt.setText("Paste a YouTube link:", juce::dontSendNotification);
		urlBox.setTextToShowWhenEmpty("https://www.youtube.com/watch?v=...", juce::Colours::grey);
		urlBox.onReturnKey = [this] { startImport(); };
		urlBox.onTextChange = [this] { updateButtons(); };

		openButton.onClick = [this] { startImport(); };
		cancelButton.onClick = [this] { importer.cancel(); };
		updateButton.onClick = [this] { importer.updateTool(); };
		revealButton.onClick = [] {
			auto dir = YouTubeImporter::getCacheDirectory();
			dir.createDirectory();
			dir.revealToUser();
		};
		clearButton.onClick = [this] {
			YouTubeImporter::clearCache();
			updateFooter();
		};
		openButton.setTooltip("Download the audio (or reuse the cached copy) and open it");
		updateButton.setTooltip("Run yt-dlp's self-update now (also happens automatically when a download fails)");
		clearButton.setTooltip("Delete every downloaded file from the cache");

		status.setJustificationType(juce::Justification::topLeft);
		status.setMinimumHorizontalScale(1.0f);
		versionLabel.setFont(juce::FontOptions(12.0f));
		versionLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
		for (auto* c : std::initializer_list<juce::Component*> { &prompt, &urlBox, &openButton, &cancelButton, &progressBar,
		                                                         &status, &versionLabel, &updateButton, &revealButton, &clearButton })
			addAndMakeVisible(c);

		importer.onFinished = [this](const YouTubeImporter::Result& result) { finished(result); };

		// Pre-fill from the clipboard when it holds a link.
		const auto clip = juce::SystemClipboard::getTextFromClipboard().trim();
		if (clip.startsWithIgnoreCase("http") && !clip.containsAnyOf(" \n"))
			urlBox.setText(clip, false);

		setOpaque(true);
		setSize(520, 220);
		updateButtons();
		updateFooter();
		startTimerHz(10);
	}

	~YouTubeImportComponent() override { importer.onFinished = nullptr; }

	void paint(juce::Graphics& g) override {
		g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
	}

	void resized() override {
		auto area = getLocalBounds().reduced(16, 14);
		prompt.setBounds(area.removeFromTop(20));
		area.removeFromTop(4);
		auto row = area.removeFromTop(28);
		cancelButton.setBounds(row.removeFromRight(80));
		row.removeFromRight(6);
		openButton.setBounds(row.removeFromRight(120));
		row.removeFromRight(8);
		urlBox.setBounds(row);
		area.removeFromTop(10);
		progressBar.setBounds(area.removeFromTop(18));
		area.removeFromTop(6);
		auto footer = area.removeFromBottom(26);
		status.setBounds(area);
		clearButton.setBounds(footer.removeFromRight(100));
		footer.removeFromRight(6);
		revealButton.setBounds(footer.removeFromRight(100));
		footer.removeFromRight(6);
		updateButton.setBounds(footer.removeFromRight(120));
		versionLabel.setBounds(footer);
	}

	void focusUrl() { urlBox.grabKeyboardFocus(); urlBox.selectAll(); }

	std::function<void()> onOpened; // the download was opened (the window closes itself)

private:
	void startImport() {
		if (importer.importUrl(urlBox.getText()))
			updateButtons();
	}

	void finished(const YouTubeImporter::Result& result) {
		updateButtons();
		updateFooter();
		if (result.file == juce::File())
			return; // the status line shows the error / "Cancelled."
		if (appController.loadFile(result.file)) {
			if (onOpened) onOpened();
		} else {
			status.setText("Downloaded, but it couldn't be opened (unsupported format?):\n" + result.file.getFullPathName(),
			               juce::dontSendNotification);
		}
	}

	void timerCallback() override {
		const auto text = importer.getStatus();
		if (status.getText() != text && (importer.isBusy() || text.isNotEmpty()))
			status.setText(text, juce::dontSendNotification);
		progress = importer.isBusy() ? importer.getProgress() : juce::jmax(0.0, importer.getProgress());
		if (wasBusy != importer.isBusy()) {
			wasBusy = importer.isBusy();
			updateButtons();
			updateFooter();
		}
	}

	void updateButtons() {
		const bool busy = importer.isBusy();
		openButton.setEnabled(!busy && urlBox.getText().trim().isNotEmpty());
		cancelButton.setEnabled(busy);
		updateButton.setEnabled(!busy);
		urlBox.setEnabled(!busy);
	}

	void updateFooter() {
		const auto version = importer.getToolVersion();
		const auto cacheMb = YouTubeImporter::getCacheSize() / (1024.0 * 1024.0);
		juce::String text = version.isNotEmpty() ? "yt-dlp " + version
		                  : (YouTubeImporter::getManagedToolFile().existsAsFile() ? "yt-dlp installed" : "yt-dlp is downloaded on first use");
		text << "   |   cache " << juce::String(cacheMb, 1) << " MB";
		versionLabel.setText(text, juce::dontSendNotification);
	}

	AppController& appController;
	YouTubeImporter& importer;

	juce::Label prompt, status, versionLabel;
	juce::TextEditor urlBox;
	juce::TextButton openButton { "Download & Open" }, cancelButton { "Cancel" };
	juce::TextButton updateButton { "Check for update" }, revealButton { "Show cache" }, clearButton { "Clear cache" };
	double progress = 0.0;
	juce::ProgressBar progressBar { progress };
	bool wasBusy = false;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YouTubeImportComponent)
};

class YouTubeImportWindow : public juce::DocumentWindow {
public:
	YouTubeImportWindow(AppController& controller, YouTubeImporter& importer)
		: DocumentWindow("Open from YouTube", juce::Colour(0xff1e1e1e), DocumentWindow::closeButton) {
		setUsingNativeTitleBar(true);
		auto* content = new YouTubeImportComponent(controller, importer);
		content->onOpened = [this] { setVisible(false); };
		setContentOwned(content, true);
		centreWithSize(getWidth(), getHeight());
	}

	/** Shows the window, front and focused on the link box (re-reads the clipboard only on creation). */
	void present() {
		setVisible(true);
		toFront(true);
		if (auto* content = dynamic_cast<YouTubeImportComponent*>(getContentComponent()))
			content->focusUrl();
	}

	void closeButtonPressed() override { setVisible(false); } // a running download continues
};
