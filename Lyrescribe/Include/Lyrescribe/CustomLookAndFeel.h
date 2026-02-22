//
// Created by Javier Sauceda on 1/31/26.
//
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "AppSettings.h"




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




class Theme
{
public:
    Theme()
        : state(ThemeIDs::theme)
    {
    }

    explicit Theme(juce::ValueTree tree)
        : state(std::move(tree))
    {
        jassert(state.hasType(ThemeIDs::theme));
    }

    //====================================================
// Defaults

    static Theme createDefaultLight()
    {
        Theme t;

        t.setName("Light");

        t.setPrimary(juce::Colour(0xFFF4F4FB));
        t.setSecondary(juce::Colour(0xFFE8E8F5));
        t.setBackground(juce::Colour(0xFFFFFFFF));
        t.setAccent(juce::Colour(0xFF5A47E0));
        t.setText(juce::Colour(0xFF1A1A2E));
        t.setPlaybackBackground(juce::Colour(0xFFEEEEFA));
        t.setWaveformBackground(juce::Colour(0xFFE0E0F0));
        t.setWaveformColour(juce::Colour(0xFF5A47E0));

        return t;
    }

    static Theme createDefaultDark()
    {
        Theme t;

        t.setName("Dark");

        t.setPrimary(juce::Colour(0xFF1E1E2E));
        t.setSecondary(juce::Colour(0xFF2A2A3D));
        t.setBackground(juce::Colour(0xFF13131F));
        t.setAccent(juce::Colour(0xFF7C6AF7));
        t.setText(juce::Colour(0xFFE2E2F0));
        t.setPlaybackBackground(juce::Colour(0xFF1A1A2A));
        t.setWaveformBackground(juce::Colour(0xFF0F0F1A));
        t.setWaveformColour(juce::Colour(0xFF7C6AF7));

        return t;
    }

    //====================================================
    // Name

    juce::String getName() const
    {
        return state[ThemeIDs::name].toString();
    }

    void setName(const juce::String& name, juce::UndoManager* um = nullptr)
    {
        state.setProperty(ThemeIDs::name, name, um);
    }

    //====================================================
    // Primary

    juce::Colour getPrimary() const
    {
        return getColourProperty(ThemeIDs::primary);
    }

    void setPrimary(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::primary, c, um);
    }

    //====================================================
    // Secondary

    juce::Colour getSecondary() const
    {
        return getColourProperty(ThemeIDs::secondary);
    }

    void setSecondary(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::secondary, c, um);
    }

    //====================================================
    // Background

    juce::Colour getBackground() const
    {
        return getColourProperty(ThemeIDs::background);
    }

    void setBackground(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::background, c, um);
    }

    //====================================================
    // Accent

    juce::Colour getAccent() const
    {
        return getColourProperty(ThemeIDs::accent);
    }

    void setAccent(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::accent, c, um);
    }

    //====================================================
    // Text

    juce::Colour getText() const
    {
        return getColourProperty(ThemeIDs::text);
    }

    void setText(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::text, c, um);
    }

    //====================================================
    // Playback Background

    juce::Colour getPlaybackBackground() const
    {
        return getColourProperty(ThemeIDs::playbackBg);
    }

    void setPlaybackBackground(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::playbackBg, c, um);
    }

    //====================================================
    // Waveform Background

    juce::Colour getWaveformBackground() const
    {
        return getColourProperty(ThemeIDs::waveformBg);
    }

    void setWaveformBackground(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::waveformBg, c, um);
    }

    //====================================================
    // Waveform Colour

    juce::Colour getWaveformColour() const
    {
        return getColourProperty(ThemeIDs::waveform);
    }

    void setWaveformColour(juce::Colour c, juce::UndoManager* um = nullptr)
    {
        setColourProperty(ThemeIDs::waveform, c, um);
    }

    //====================================================
    // Access underlying tree

    juce::ValueTree getState() const { return state; }

private:
    juce::ValueTree state;

    //====================================================
    // Helpers

    juce::Colour getColourProperty(const juce::Identifier& id) const
    {
        if (!state.hasProperty(id))
            return juce::Colours::transparentBlack;

        return juce::Colour::fromString(state[id].toString());
    }

    void setColourProperty(const juce::Identifier& id,
        juce::Colour c,
        juce::UndoManager* um)
    {
        state.setProperty(id, c.toString(), um);
    }
};

class ThemeManager : public juce::ValueTree::Listener,
    public juce::ChangeBroadcaster
{
public:
    explicit ThemeManager(juce::ValueTree appSettingsRoot)
        : appState(appSettingsRoot)
    {
        jassert(appState.isValid());

        themesTree = appState.getChildWithName(IDs::themes);
        settingsTree = appState.getChildWithName(IDs::settings);

        jassert(themesTree.isValid());
        jassert(settingsTree.isValid());

        settingsTree.addListener(this);
    }

    ~ThemeManager() override
    {
        if (settingsTree.isValid())
            settingsTree.removeListener(this);
    }

    //==========================================================

    Theme getCurrentTheme() const
    {
        auto currentName = settingsTree[IDs::currentTheme].toString();

        for (auto child : themesTree)
        {
            if (child[IDs::name].toString() == currentName)
                return Theme(child);
        }

        // Fallback
        return Theme::createDefaultDark();
    }

    void setCurrentTheme(const juce::String& name)
    {
        if (settingsTree[IDs::currentTheme].toString() != name)
            settingsTree.setProperty(IDs::currentTheme, name, nullptr);
    }

private:
    //==========================================================

    void valueTreePropertyChanged(juce::ValueTree& tree,
        const juce::Identifier& property) override
    {
        if (tree == settingsTree && property == IDs::currentTheme)
            sendChangeMessage();
    }

    //==========================================================

    juce::ValueTree appState;
    juce::ValueTree themesTree;
    juce::ValueTree settingsTree;
};