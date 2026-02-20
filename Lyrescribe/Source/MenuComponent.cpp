//
// Created by Javier Sauceda on 2/17/26.
//

#include "MenuComponent.h"

#include <memory>

MenuComponent::MenuComponent() {
    // `this` already implements the `MenuBarModel` so this is going to return a
    // `MenuBarComponent` with the Model already setup.
    menuComponent = std::make_unique<juce::MenuBarComponent>(this);
    // getting the new component to show up.
    addAndMakeVisible(menuComponent.get());
    MenuComponent::resized(); // this is NEEDED for the first time rendering.
}

MenuComponent::~MenuComponent() {}

void MenuComponent::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::beige);

    g.setFont (juce::Font (20.0f));
    g.setColour (juce::Colours::black);
}

void MenuComponent::resized() {
    //setting the size of our normal component.
    setSize(getParentWidth(), 20);
    // setting the size of the menuComponent inside this component.
    menuComponent.get()->setSize(getParentWidth(), 20);
}

juce::StringArray MenuComponent::getMenuBarNames() {
    return {"Instrument", "Settings", "Edit"};
}

juce::PopupMenu MenuComponent::getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) {
    juce::PopupMenu menu;

    if (menuName == "Instrument") {
        menu.addItem(1, "Initialize");
        menu.addSeparator();
        menu.addItem(2, "Load");
        menu.addItem(3, "Save");
        menu.addItem(4, "Save as");
        menu.addSeparator();
        menu.addItem(5, "Exit");
    } else if (menuName == "Settings") {
        menu.addItem(15, "Theme");
        menu.addItem(16, "Scale+");
        menu.addItem(17, "Scale-");
    } else if (menuName == "Edit") {
        menu.addItem(21, "undo");
    }

    return menu;
}

void MenuComponent::menuItemSelected(int menuItemID, int topLevelMenuIndex) {
    switch (menuItemID) {
        case 1:
            std::cout << "Initialize selected" << "\n";
            break;
        case 5:
            std::cout << "Exit selected";
            break;
        default:
            break;
    }
}