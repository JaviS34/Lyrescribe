#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include "ThemeSettings.h"

namespace IDs {
	const juce::Identifier appSettings("appSettings");
	const juce::Identifier themeSettings("themeSettings");

	const juce::Identifier fileName("fileName");
	const juce::Identifier fileLoaded("fileLoaded");
	const juce::Identifier fileLength("fileLength");
	const juce::Identifier filePath("filePath");
	const juce::Identifier followMode("followMode");
	const juce::Identifier pianoVisible("pianoVisible");
	const juce::Identifier previewVolume("previewVolume");
	const juce::Identifier duckingEnabled("duckingEnabled");
	const juce::Identifier limiterEnabled("limiterEnabled");
	const juce::Identifier notePreset("notePreset");
	const juce::Identifier playbackSpeed("playbackSpeed");
	const juce::Identifier neuralDetection("neuralDetection");
	const juce::Identifier staffVisible("staffVisible");
	const juce::Identifier pianoPanelHeight("pianoPanelHeight");
	const juce::Identifier controlsHeight("controlsHeight");
}

/**
 * How the waveform view follows the playhead during playback. A user setting (lives in the
 * ValueTree so it can move to a settings screen later).
 */
enum class FollowMode {
	page = 0,       // flip to the next page when the playhead leaves the view
	continuous = 1, // keep the playhead centred and scroll with it (except at the file's ends)
	off = 2,        // never move the view; manual scrolling switches to this
};

/**
 * This class serves to contain state pertinent to the app as a whole: the currently
 * loaded file and the active theme. Properties are stored as a value tree that will
 * broadcast changes as they are updated.
 */
class AppState : public juce::ChangeBroadcaster, private juce::ValueTree::Listener
{
public:

	AppState():
	appSettingsTree(IDs::appSettings),
	theme(getOrCreateChild(ThemeIDs::theme))  {
		initializeDefaults();
		appSettingsTree.addListener(this);
	} //defining a constructor with no arguments - fresh state

	// ===== Getters =====
	bool getFileLoadedFlag() const;
	juce::String getLoadedFileName() const;
	double getLoadedFileLengthSeconds() const;
	juce::String getFilePath() const;
	FollowMode getFollowMode() const;
	// Piano / note preview (user settings; candidates for the settings screen)
	bool getPianoVisible() const;
	float getPreviewVolume() const;   // 0..1
	bool getDuckingEnabled() const;
	bool getLimiterEnabled() const;
	int getNotePreset() const;        // NotePreset value
	double getPlaybackSpeed() const;  // 0.25..2, 1 = original
	bool getNeuralDetection() const;  // use Basic Pitch for the keys when available
	bool getStaffVisible() const;     // staff notation beside the keyboard
	int getPianoPanelHeight() const;  // user-resized heights (px)
	int getControlsHeight() const;
	ThemeSettings getThemeSettings(){return theme;}

	// ===== Setters =====
	void setFileLoadedFlag(bool);
	void setLoadedFileName(const juce::String& name);
	void setLoadedFileLength(double);
	void setFilePath(const juce::String& path);
	void setFollowMode(FollowMode mode);
	void setPianoVisible(bool visible);
	void setPreviewVolume(float volume01);
	void setDuckingEnabled(bool enabled);
	void setLimiterEnabled(bool enabled);
	void setNotePreset(int preset);
	void setPlaybackSpeed(double speed);
	void setNeuralDetection(bool enabled);
	void setStaffVisible(bool visible);
	void setPianoPanelHeight(int height);
	void setControlsHeight(int height);

	juce::ValueTree getSettingsTree(){return appSettingsTree;}


private:
	//This should never be called from the audio engine as it isn't RT safe
	juce::ValueTree appSettingsTree;
	ThemeSettings theme;

	 //===========Value Tree===================
	void initializeDefaults();

	void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) override;

	juce::ValueTree getOrCreateChild (const juce::Identifier& id)
	{
		auto child = appSettingsTree.getChildWithName (id);
		if (! child.isValid())
		{
			child = juce::ValueTree (id);
			appSettingsTree.addChild (child, -1, nullptr);
		}
		return child;
	}


	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AppState)
};
