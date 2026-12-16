#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "State/ThemeSettings.h"

class ThemeEditorComponent
        : public juce::Component,
          public juce::ChangeListener {
public:
    ThemeEditorComponent(ThemeSettings &t)
            : theme(t) {
        addAndMakeVisible(primaryPicker);
        addAndMakeVisible(backgroundPicker);
        addAndMakeVisible(accentPicker);

        // Initial values
        primaryPicker.setCurrentColour(theme.getPlayhead());
        backgroundPicker.setCurrentColour(theme.getWaveformBackground());
        accentPicker.setCurrentColour(theme.getWaveform());

        // Register listeners
        primaryPicker.addChangeListener(this);
        backgroundPicker.addChangeListener(this);
        accentPicker.addChangeListener(this);
    }

    ~ThemeEditorComponent() override {
        primaryPicker.removeChangeListener(this);
        backgroundPicker.removeChangeListener(this);
        accentPicker.removeChangeListener(this);
    }

    void changeListenerCallback(juce::ChangeBroadcaster *source) override {
        if (source == &primaryPicker)
            theme.setPlayhead(primaryPicker.getCurrentColour());

        else if (source == &backgroundPicker)
            theme.setWaveformBackground(backgroundPicker.getCurrentColour());

        else if (source == &accentPicker)
            theme.setWaveform(accentPicker.getCurrentColour());
    }

    void resized() override {
        auto area = getLocalBounds().reduced(10);
        auto height = area.getHeight() / 3;

        primaryPicker.setBounds(area.removeFromTop(height));
        backgroundPicker.setBounds(area.removeFromTop(height));
        accentPicker.setBounds(area);
    }

private:
    ThemeSettings &theme;

    juce::ColourSelector primaryPicker;
    juce::ColourSelector backgroundPicker;
    juce::ColourSelector accentPicker;
};
