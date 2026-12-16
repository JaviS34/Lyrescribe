#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "State/AppState.h"
#include "Playback/AppController.h"

class RulerComponent : public juce::Component, public juce::ChangeListener {
public:
    RulerComponent(AppState& state, AppController& controller)
        : appController(controller), themeSettings(state.getThemeSettings()) {
        appController.addChangeListener(this);
        themeSettings.onChange = [this] { repaint(); };
    }

    ~RulerComponent() override {
        appController.removeChangeListener(this);
    }

    enum class RulerUnitType {
        seconds,
        bars
    };

    void setRulerType(RulerUnitType rulerUnitType_) { rulerUnitType = rulerUnitType_; }

    void setEndpoints(double leftEndpoint, double rightEndpoint) {
        if (rulerUnitType != RulerUnitType::seconds) return;
        rulerLeftEndpoint  = leftEndpoint;
        rulerRightEndpoint = rightEndpoint;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        if (!fileLoaded) {
            g.fillAll(themeSettings.getBackground());
            g.drawFittedText("File Not Loaded", getLocalBounds(),
                             juce::Justification::centred, 1);
            return;
        }

        g.fillAll(themeSettings.getBackground());

        const double visibleDuration = rulerRightEndpoint - rulerLeftEndpoint;
        if (visibleDuration <= 0.0) return;

        const double interval = getTickInterval(visibleDuration);
        const float  height   = static_cast<float>(getHeight());
        const double firstTick = std::ceil(rulerLeftEndpoint / interval) * interval;

        g.setColour(juce::Colours::white);

        for (double t = firstTick; t <= rulerRightEndpoint; t += interval) {
            const float x = timeToX(t);
            const bool isWhole = (std::fmod(t, 1.0) < 0.001);
            const float tickHeight = isWhole ? height : height * 0.5f;

            g.drawVerticalLine(static_cast<int>(x), 0.0f, tickHeight);

            if (isWhole) {
                const int totalSeconds = static_cast<int>(std::round(t));
                const int mins = totalSeconds / 60;
                const int secs = totalSeconds % 60;

                juce::String label = mins > 0
                    ? juce::String(mins) + ":" + juce::String(secs).paddedLeft('0', 2)
                    : juce::String(secs) + "s";

                g.drawText(label,
                           static_cast<int>(x) + 3, 0, 50, static_cast<int>(height),
                           juce::Justification::centredLeft, false);
            }
        }
    }

    void resized() override {}

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        if (source == &appController) {
            fileLoaded = appController.getLoadedFileFlag();
            // Reset endpoints to show the full file when loaded
            if (fileLoaded) {
                rulerLeftEndpoint  = 0.0;
                rulerRightEndpoint = appController.getLoadedFileLengthSeconds();
            }
            repaint();
        }
    }

    float timeToX(double seconds) const {
        double ratio = (seconds - rulerLeftEndpoint) / (rulerRightEndpoint - rulerLeftEndpoint);
        return static_cast<float>(ratio * getWidth());
    }

    double getTickInterval(double visibleDuration) const {
        double rawInterval = visibleDuration / (getWidth() / 80.0);
        const double candidates[] = { 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0, 300.0 };
        for (double c : candidates)
            if (c >= rawInterval)
                return c;
        return 300.0;
    }

    RulerUnitType rulerUnitType    { RulerUnitType::seconds };
    double rulerLeftEndpoint       = 0.0;
    double rulerRightEndpoint      = 30.0;  // overwritten on file load
    bool   fileLoaded              = false;

    AppController& appController;
    ThemeSettings themeSettings;
};
