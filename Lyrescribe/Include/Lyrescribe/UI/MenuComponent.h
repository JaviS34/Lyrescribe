//
// Created by Javier Sauceda on 2/17/26.
//
#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Playback/AppController.h"

/** Represents the possible menu positions. */
	enum class MenuBarPosition
	{
		window,
		global,
		burger
	};


enum CommandIDs
{
	openFile = 3000,
	closeFile,
	closeApp,
	settings,
	togglePlayback,
	restartPlayback,
	darkTheme,
	lightTheme,
	themePicker,
	zoomIn,
	zoomOut,
	zoomToFit,
	followPage,
	followContinuous,
	followOff,
	togglePiano,
	noteDetectionSettings,
	toggleDucking,
	toggleLimiter,
	toggleNeuralDetection,
	toggleStaff,
	openFromYouTube,
};
// We do not need to implement the `MenuBarComponent`,
// it is added as a class member.
class MenuComponent : public juce::Component,
	public juce::MenuBarModel
{
public:
	//========================================
	//TODO check what explicit does here, it was suggested by clion
	 MenuComponent(AppController& controller, juce::ApplicationCommandManager& command_manager);
	~MenuComponent() override;
	//========================================
	void paint(juce::Graphics& g) override;
	void resized() override;
	//========================================
	juce::StringArray getMenuBarNames() override;
	juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override;
	void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

	//Useful command implementation
	/*
	void getAllCommands (juce::Array<juce::CommandID>& c) override
	{
		juce::Array<juce::CommandID> commands { CommandIDs::openFile,
									CommandIDs::closeFile,
									CommandIDs::closeApp };
		c.addArray (commands);
	}
	*/


private:
	AppController& appController;
	std::unique_ptr<juce::MenuBarComponent> menuComponent;
	MenuBarPosition menuBarPosition = MenuBarPosition::global;
	juce::ApplicationCommandManager& commandManager;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MenuComponent)
};