#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

/**
 * Invisible grab strip over the gap above a bottom panel. Dragging it reports the vertical drag
 * distance since the press (up = negative), so the owner resizes the panel below it; the strip shows
 * a faint grip line while hovered or dragged. Double-click requests the default size.
 */
class PanelResizeHandle : public juce::Component, public juce::SettableTooltipClient {
public:
	std::function<void()> onDragStart;
	std::function<void(int deltaY)> onDrag;
	std::function<void()> onReset;
	juce::Colour gripColour { juce::Colours::grey };

	PanelResizeHandle() {
		setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
		setWantsKeyboardFocus(false);
		setRepaintsOnMouseActivity(true);
	}

	void paint(juce::Graphics& g) override {
		if (!isMouseOverOrDragging())
			return;
		const auto b = getLocalBounds().toFloat();
		g.setColour(gripColour.withAlpha(isMouseButtonDown() ? 0.7f : 0.4f));
		g.fillRoundedRectangle(juce::Rectangle<float>(36.0f, 3.0f).withCentre(b.getCentre()), 1.5f);
	}

	void mouseDown(const juce::MouseEvent&) override { if (onDragStart) onDragStart(); }
	void mouseDrag(const juce::MouseEvent& e) override { if (onDrag) onDrag(e.getDistanceFromDragStartY()); }
	void mouseDoubleClick(const juce::MouseEvent&) override { if (onReset) onReset(); }
};
