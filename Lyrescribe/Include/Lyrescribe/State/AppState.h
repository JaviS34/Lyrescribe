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
}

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
	ThemeSettings getThemeSettings(){return theme;}

	// ===== Setters =====
	void setFileLoadedFlag(bool);
	void setLoadedFileName(const juce::String& name);
	void setLoadedFileLength(double);
	void setFilePath(const juce::String& path);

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
