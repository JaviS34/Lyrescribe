#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>

#include <utility>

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

class ThemeSettings : private juce::ValueTree::Listener {
public:
	ThemeSettings(juce::ValueTree tree):themeSettings(std::move(tree)) {
		themeSettings.addListener(this);
	}

	// Components each hold their own copy (from AppState::getThemeSettings()), so copies
	// must register as listeners too, otherwise their onChange never fires. onChange is
	// intentionally not copied: each owner sets its own callback.
	ThemeSettings(const ThemeSettings& other) : themeSettings(other.themeSettings) {
		themeSettings.addListener(this);
	}

	ThemeSettings& operator=(const ThemeSettings& other) {
		if (this != &other) {
			themeSettings.removeListener(this);
			themeSettings = other.themeSettings;
			themeSettings.addListener(this);
		}
		return *this;
	}

	~ThemeSettings() override {
		themeSettings.removeListener(this);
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

	// Loop region/handle colour: the accent while looping is on, a neutral "disabled" grey while off.
	juce::Colour getLoopColour(bool loopingEnabled) const
	{
		return loopingEnabled ? getAccent() : getText().withSaturation(0.0f).withMultipliedAlpha(0.45f);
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
