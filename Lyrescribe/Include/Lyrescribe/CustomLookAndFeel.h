//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "GLOBAL_CONSTANTS.h"

static Theme defaultDarkTheme()
{
	Theme t;
	t.name                = "Dark";
	t.primary             = juce::Colour(0xFF1E1E2E); // deep navy-charcoal
	t.secondary           = juce::Colour(0xFF2A2A3D); // slightly lifted surface
	t.background          = juce::Colour(0xFF13131F); // near-black with blue tint
	t.accent              = juce::Colour(0xFF7C6AF7); // soft purple
	t.text                = juce::Colour(0xFFE2E2F0); // cool off-white
	t.playbackBackground  = juce::Colour(0xFF1A1A2A); // subtle distinction from bg
	t.waveformBackground  = juce::Colour(0xFF0F0F1A); // darkest layer
	t.waveformColor       = juce::Colour(0xFF7C6AF7); // matches accent
	return t;
}

static Theme defaultLightTheme()
{
	Theme t;
	t.name                = "Light";
	t.primary             = juce::Colour(0xFFF4F4FB); // warm off-white
	t.secondary           = juce::Colour(0xFFE8E8F5); // slightly darker surface
	t.background          = juce::Colour(0xFFFFFFFF); // clean white
	t.accent              = juce::Colour(0xFF5A47E0); // deeper purple for contrast on light
	t.text                = juce::Colour(0xFF1A1A2E); // near-black with hue
	t.playbackBackground  = juce::Colour(0xFFEEEEFA); // soft distinction
	t.waveformBackground  = juce::Colour(0xFFE0E0F0); // muted base
	t.waveformColor       = juce::Colour(0xFF5A47E0); // matches accent
	return t;
}

class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
	CustomLookAndFeel();
	void drawButtonBackground(juce::Graphics& g, juce::Button& button,
		const juce::Colour& backgroundColour,
		bool shouldDrawButtonAsHighlighted,
		bool shouldDrawButtonAsDown) override;
	/*
		void drawLinearSlider(
				juce::Graphics& g,
				int x, int y, int width, int height,
				float sliderPos,
				float minSliderPos,
				float maxSliderPos,
				const juce::Slider::SliderStyle,
				juce::Slider& slider) override;
				*/

				//void drawLabel (juce::Graphics&, juce::Label&) override;

				//Slider overriding

	int getSliderThumbRadius(juce::Slider& slider) override;
	void drawLinearSliderThumb(
		juce::Graphics& g,
		int x, int y, int width, int height,
		float sliderPos,
		float minSliderPos,
		float maxSliderPos,
		const juce::Slider::SliderStyle style,
		juce::Slider& slider) override;

};

class ThemeManager
{
public:
	struct Listener {
		virtual ~Listener() = default;
		virtual void themeChanged(const Theme& newTheme) = 0;
	};

	static ThemeManager& getInstance()
	{
		static ThemeManager instance;
		return instance;
	}

	const Theme& getCurrent() const { return currentTheme; }

	void setTheme(const Theme& theme)
	{
		currentTheme = theme;
		for (auto* l : listeners)
			l->themeChanged(currentTheme);
		saveCurrentTheme();
	}

	void addListener(Listener* l)    { listeners.addIfNotAlreadyThere(l); }
	void removeListener(Listener* l) { listeners.removeAllInstancesOf(l); }

	// Built-in presets
	static Theme darkTheme()  {return defaultDarkTheme();}
	static Theme lightTheme() {return defaultLightTheme();}

	// Persist to app data dir
	void saveCurrentTheme()
	{
		auto file = getThemeFile();
		file.replaceWithText(juce::JSON::toString(currentTheme.toVar()));
	}

	void loadSavedTheme()
	{
		auto file = getThemeFile();
		if (file.existsAsFile())
		{
			auto v = juce::JSON::parse(file.loadFileAsString());
			if (!v.isVoid())
				currentTheme = Theme::fromVar(v);
		}
		else {
			currentTheme = defaultLightTheme();
		}
	}

	// Save/load user's custom theme library
	void saveCustomTheme(const Theme& t)
	{
		customThemes.add(t);
		// serialize the full list similarly
	}

	const juce::Array<Theme>& getCustomThemes() const { return customThemes; }

private:
	ThemeManager() = default;
	Theme currentTheme = darkTheme();
	juce::Array<Theme> customThemes;
	juce::Array<Listener*> listeners;

	juce::File getThemeFile()
	{
		return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
				   .getChildFile("YourApp/theme.json");
	}
};

