//
// Created by Javier Sauceda on 2/17/26.
//

#include "UI/MenuComponent.h"

#include <memory>



MenuComponent::MenuComponent(AppController& controller, juce::ApplicationCommandManager& command_manager) :
appController(controller),
commandManager(command_manager) {
	// `this` already implements the `MenuBarModel` so this is going to return a
	// `MenuBarComponent` with the Model already setup.
	menuComponent = std::make_unique<juce::MenuBarComponent>(this);


	//This component should not register commands here, otherwise it'll be fragmented
	// getting the new component to show up.
	addAndMakeVisible(menuComponent.get());
	// Rebuild menus when command state changes (ticks for follow mode, Close File enabled state).
	setApplicationCommandManagerToWatch(&commandManager);
	MenuComponent::resized(); // this is NEEDED for the first time rendering.

	#if JUCE_MAC
	setMacMainMenu (menuBarPosition == MenuBarPosition::global ? this : nullptr);
	#endif
}

MenuComponent::~MenuComponent()
{
	//this will cause a crash if not cleared.
#if JUCE_MAC
	setMacMainMenu(nullptr);
#endif
}

void MenuComponent::paint(juce::Graphics& g) {
	g.fillAll(juce::Colours::beige);

	g.setFont(juce::FontOptions(20.0f));
	g.setColour(juce::Colours::black);
}

void MenuComponent::resized()
{
	menuComponent->setBounds(getLocalBounds());
}

juce::StringArray MenuComponent::getMenuBarNames()
{
	return { "File", "Edit", "View", "Settings"};
}

juce::PopupMenu MenuComponent::getMenuForIndex(int, const juce::String& menuName) {
	juce::PopupMenu menu;

	if (menuName == "File") {
			menu.addCommandItem(&commandManager, CommandIDs::openFile);
			menu.addCommandItem(&commandManager, CommandIDs::openFromYouTube);
			menu.addCommandItem(&commandManager, CommandIDs::closeFile);
			menu.addSeparator();
			menu.addCommandItem(&commandManager, CommandIDs::closeApp);
	}
	else if (menuName == "Edit") {
		menu.addCommandItem(&commandManager,CommandIDs::openFile );
	}
	else if (menuName == "View") {
		menu.addCommandItem(&commandManager, CommandIDs::zoomIn);
		menu.addCommandItem(&commandManager, CommandIDs::zoomOut);
		menu.addCommandItem(&commandManager, CommandIDs::zoomToFit);
		menu.addSeparator();
		menu.addCommandItem(&commandManager, CommandIDs::followPage);
		menu.addCommandItem(&commandManager, CommandIDs::followContinuous);
		menu.addCommandItem(&commandManager, CommandIDs::followOff);
		menu.addSeparator();
		menu.addCommandItem(&commandManager, CommandIDs::togglePiano);
		menu.addCommandItem(&commandManager, CommandIDs::toggleStaff);
	}
	else if (menuName == "Settings") {
		menu.addCommandItem(&commandManager, CommandIDs::settings);
		menu.addCommandItem(&commandManager, CommandIDs::darkTheme);
		menu.addCommandItem(&commandManager, CommandIDs::lightTheme);
		menu.addCommandItem(&commandManager,CommandIDs::themePicker);
		menu.addSeparator();
		menu.addCommandItem(&commandManager, CommandIDs::noteDetectionSettings);
		menu.addCommandItem(&commandManager, CommandIDs::toggleNeuralDetection);
		menu.addCommandItem(&commandManager, CommandIDs::toggleDucking);
		menu.addCommandItem(&commandManager, CommandIDs::toggleLimiter);
	}

	return menu;
}

void MenuComponent::menuItemSelected(const int menuItemID, int) {
	switch (menuItemID) {
	case 1:
		std::cout << "Open File Selected" << "\n";
		break;
	default:
		break;
	}
}

