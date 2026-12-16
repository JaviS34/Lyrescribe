#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "State/ThemeSettings.h"
#include "ThemeEditorComponent.h"

class ThemeEditorWindow : public juce::DocumentWindow {
public:
    ThemeEditorWindow(ThemeSettings &theme)
            : DocumentWindow("Theme Editor",
                             juce::Colours::darkgrey,
                             DocumentWindow::allButtons) {
        setUsingNativeTitleBar(true);
        setResizable(true, true);

        setContentOwned(new ThemeEditorComponent(theme), true);

        centreWithSize(400, 600);
        setVisible(true);
    }

    void closeButtonPressed() override {
        setVisible(false); // or delete if you prefer
    }
};
