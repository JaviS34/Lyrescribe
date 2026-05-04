#pragma once
//#include <juce_audio_basics/juce_audio_basics.h>
//#include <juce_audio_devices/juce_audio_devices.h>
//#include <juce_audio_formats/juce_audio_formats.h>
//#include <juce_audio_processors/juce_audio_processors.h>
//#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
//#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>

#include <utility>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CustomLookAndFeel.h"
//#include <juce_gui_extra/juce_gui_extra.h>


/**
 * Enum for the state of the audio file playback.
 */

enum class PlaybackState {
	Starting,
	Playing,    //actual state
	Pausing,
	Paused,     //actual state
	Stopping,
	Stopped,    //actual state
};

/**
 * Playhead modes to choose from.
 */
enum class PlayheadMode {
	FollowingTransport, //the playhead follows the current playback position.
	AnimatingSeek, //the playhead is animating a movement (TODO check if truly needed)
	Scrubbing //the playhead is moving without changing the playback position
};
/*
namespace IDs
{
	const juce::Identifier themes{ "Themes" };
	const juce::Identifier settings{ "Settings" };
	const juce::Identifier currentTheme{ "currentTheme" };
	const juce::Identifier name{ "name" };
}
*/
namespace ThemeIDs
{
	static const juce::Identifier theme{ "Theme" };
	static const juce::Identifier name{ "name" };
	static const juce::Identifier primary{ "primary" };
	static const juce::Identifier secondary{ "secondary" };
	static const juce::Identifier background{ "background" };
	static const juce::Identifier accent{ "accent" };
	static const juce::Identifier text{ "text" };
	static const juce::Identifier playbackBg{ "playbackBackground" };
	static const juce::Identifier waveformBg{ "waveformBackground" };
	static const juce::Identifier waveform{ "waveformColor" };
	static const juce::Identifier playhead{ "playheadColor" };
}

namespace IDs {
	const juce::Identifier appSettings("appSettings");
	const juce::Identifier themeSettings("themeSettings");

	const juce::Identifier fileName("fileName");
	const juce::Identifier fileLoaded("fileLoaded");
	const juce::Identifier fileLength("fileLength");
	const juce::Identifier filePath("filePath");


	//const juce::Identifier visualPosition("visualPosition");
	//const juce::Identifier playbackPosition("playbackPosition");

	//const juce::Identifier playbackState("playbackState");
	//const juce::Identifier playheadMode("playheadMode");
}


class ThemeSettings : private juce::ValueTree::Listener {
public:
	ThemeSettings(juce::ValueTree tree):themeSettings(std::move(tree)) {
		themeSettings.addListener(this);
	}
//Getters and Setters=========================

	juce::String getName() const
	{
		return themeSettings.getProperty(ThemeIDs::name, "").toString();
	}

	void setName(const juce::String& newName)
	{
		themeSettings.setProperty(ThemeIDs::name, juce::var(newName), nullptr);
	}

	juce::Colour getPrimary() const
	{
		return getColour(ThemeIDs::primary);
	}

	void setPrimary(juce::Colour c)
	{
		setColour(ThemeIDs::primary, c);
	}

	juce::Colour getSecondary() const
	{
		return getColour(ThemeIDs::secondary);
	}

	void setSecondary(juce::Colour c)
	{
		setColour(ThemeIDs::secondary, c);
	}

	juce::Colour getBackground() const
	{
		return getColour(ThemeIDs::background);
	}

	void setBackground(juce::Colour c)
	{
		setColour(ThemeIDs::background, c);
	}

	juce::Colour getAccent() const
	{
		return getColour(ThemeIDs::accent);
	}

	void setAccent(juce::Colour c)
	{
		setColour(ThemeIDs::accent, c);
	}

	juce::Colour getText() const
	{
		return getColour(ThemeIDs::text);
	}

	void setText(juce::Colour c)
	{
		setColour(ThemeIDs::text, c);
	}

	juce::Colour getPlaybackBackground() const
	{
		return getColour(ThemeIDs::playbackBg);
	}

	void setPlaybackBackground(juce::Colour c)
	{
		setColour(ThemeIDs::playbackBg, c);
	}

	juce::Colour getWaveformBackground() const
	{
		return getColour(ThemeIDs::waveformBg);
	}

	void setWaveformBackground(juce::Colour c)
	{
		setColour(ThemeIDs::waveformBg, c);
	}

	juce::Colour getWaveform() const
	{
		return getColour(ThemeIDs::waveform);
	}

	void setWaveform(juce::Colour c)
	{
		setColour(ThemeIDs::waveform, c);
	}

	juce::Colour getPlayhead() const
	{
		return getColour(ThemeIDs::playhead);
	}

	void setPlayhead(juce::Colour c)
	{
		setColour(ThemeIDs::playhead, c);
	}

	std::function<void()> onChange;

private:
	juce::ValueTree themeSettings;

	//==== Internal helpers ====
	juce::Colour getColour (const juce::Identifier &id) const
	{
		//TODO major jumbo mumbo here
		return juce::Colour(
			static_cast<juce::uint32>(
				static_cast<int>(
					themeSettings.getProperty(id, juce::var(static_cast<int>(0xff000000))))
));
	}

	void setColour (const juce::Identifier &id, juce::Colour c)
	{
		themeSettings.setProperty(id, static_cast<int>(c.getARGB()), nullptr);
	}

	//==== ValueTree Listener ====
	void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override
	{
		if (onChange)
			onChange();
	}
};

/**
 * This class serves to contain settings pertinent to the app as a whole.
 * Properties are stores as a value tree that will broadcast changes
 * as they are updated.
 */
class AppSettings : public juce::ChangeBroadcaster, private juce::ValueTree::Listener
{
public:

	AppSettings():
	appSettingsTree(IDs::appSettings),
	theme(getOrCreateChild(ThemeIDs::theme))  {
		initializeDefaults();
		appSettingsTree.addListener(this);
	} //defining a constructor with no arguments - fresh state

	//juce::ValueTree getState()                  const { return appSettingsTree; }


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
	//However, should these be public? Put it here because it was initializing after the function call to add children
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


	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AppSettings)
};