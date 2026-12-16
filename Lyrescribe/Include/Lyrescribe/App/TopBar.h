#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <utility>

class TopBar : public juce::Component {
public:
    TopBar() {
        addAndMakeVisible(fileInfo);
        addAndMakeVisible(openFileButton);
        addAndMakeVisible(lightTheme);
        addAndMakeVisible(darkTheme);
        addAndMakeVisible(themePicker);

        openFileButton.setButtonText("Open Sound File...");
        lightTheme.setButtonText("Light Theme");
        darkTheme.setButtonText("Dark Theme");
        themePicker.setButtonText("Theme Picker");

        fileInfo.setText("No file loaded", juce::dontSendNotification);
        fileInfo.setJustificationType(juce::Justification::centred);
    }

    void resized() override {
        juce::Grid grid;
        using Track = juce::Grid::TrackInfo;
        using Px = juce::Grid::Px;
        using Fr = juce::Grid::Fr;

        grid.templateColumns = {
                Track(Fr(4)),   // file info expands
                Track(Fr(2)),
                Track(Fr(1)),
                Track(Fr(1)),
                Track(Fr(1))
        };

        grid.templateRows = {Track(Fr(1))};

        grid.items = {
                juce::GridItem(fileInfo),
                juce::GridItem(openFileButton),
                juce::GridItem(lightTheme),
                juce::GridItem(darkTheme),
                juce::GridItem(themePicker)
        };

        grid.performLayout(getLocalBounds().reduced(5));
    }

    // === Public API (this is the only way MainComponent talks to it) ===

    void setFileInfoText(const juce::String &text) {
        fileInfo.setText(text, juce::dontSendNotification);
    }

    void onOpenFile(std::function<void()> fn) {
        openFileButton.onClick = std::move(fn);
    }

    void onLightTheme(std::function<void()> fn) {
        lightTheme.onClick = std::move(fn);
    }

    void onDarkTheme(std::function<void()> fn) {
        darkTheme.onClick = std::move(fn);
    }

    void onThemePicker(std::function<void()> fn) {
        themePicker.onClick = std::move(fn);
    }

private:
    juce::Label fileInfo;
    juce::TextButton openFileButton;
    juce::TextButton lightTheme;
    juce::TextButton darkTheme;
    juce::TextButton themePicker;
};
