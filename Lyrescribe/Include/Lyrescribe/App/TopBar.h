#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <utility>

/**
 * Strip above the waveform: the loaded file's name (centred) and a small "Follow" toggle on the
 * right for quickly switching the view to follow the playhead. File/theme actions live in the
 * menu bar; opening a file from the empty state is the button inside the waveform.
 */
class TopBar : public juce::Component {
public:
    TopBar() {
        addAndMakeVisible(fileInfo);
        fileInfo.setJustificationType(juce::Justification::centred);

        addAndMakeVisible(followButton);
        followButton.setButtonText("Follow");
        followButton.setTooltip("Keep the playhead centred while playing");
        followButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::lightgreen);
        followButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        followButton.onClick = [this] {
            if (onFollowClicked)
                onFollowClicked();
        };
    }

    void resized() override {
        auto area = getLocalBounds().reduced(5);
        // Small fixed-size toggle on the right; the label stays centred on the whole bar.
        followButton.setBounds(area.removeFromRight(70).withSizeKeepingCentre(70, 24));
        fileInfo.setBounds(getLocalBounds().reduced(80, 5));
    }

    // === Public API (this is the only way MainComponent talks to it) ===

    void setFileInfoText(const juce::String& text) {
        fileInfo.setText(text, juce::dontSendNotification);
    }

    /** Lit when the view is in "follow cursor" (continuous) mode. */
    void setFollowActive(bool active) {
        followButton.setToggleState(active, juce::dontSendNotification);
    }

    /** Following only means something with a file loaded. */
    void setFollowEnabled(bool enabled) {
        followButton.setEnabled(enabled);
    }

    std::function<void()> onFollowClicked;

private:
    juce::Label fileInfo;
    juce::TextButton followButton;
};
