#include "UI/WaveformDisplay.h"
#include "GLOBAL_CONSTANTS.h"
#include "UI/WaveformRenderer.h"

//===================Layout / visible range================================
void WaveformDisplay::resized()
{
	auto area = getLocalBounds();
	// Ruler spans the full width so its border lines up with the waveform box below.
	// There's no gap: the waveform's top border is the divider, making them one panel.
	rulerComponent.setBounds(area.removeFromTop(LyreGlobals::RULER_HEIGHT));
	// Overview/scrollbar strip sits flush under the waveform the same way: no gap, and the
	// waveform's bottom border is the divider (the overview draws no top border).
	overview.setBounds(area.removeFromBottom(LyreGlobals::OVERVIEW_HEIGHT));

	// Half-pixel inset so the 1px border lands on whole pixels (matches RulerComponent::getBox()).
	waveformBox = area.toFloat().reduced(0.5f);
	waveformOutline.clear();
	waveformOutline.addRoundedRectangle(waveformBox.getX(), waveformBox.getY(), waveformBox.getWidth(), waveformBox.getHeight(),
	                                    LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::WFM_CORNER_ROUNDNESS,
	                                    false, false, false, false); // square: joined to ruler and overview
	plotArea = waveformBox.reduced(LyreGlobals::WFM_PLOT_INSET_X, LyreGlobals::BORDER_THICKNESS);
	openFileButton.setBounds(juce::Rectangle<int>(140, 32).withCentre(waveformBox.getCentre().toInt().translated(-76, 28)));
	youTubeButton.setBounds(juce::Rectangle<int>(140, 32).withCentre(waveformBox.getCentre().toInt().translated(76, 28)));

	// A narrower plot raises the zoom limit; re-apply it.
	if (!visibleRange.isEmpty())
		setVisibleRange(visibleRange);
}

void WaveformDisplay::setVisibleRange(juce::Range<double> newRange)
{
	// Keep the view inside the file and no narrower than the peak data can resolve;
	// an empty range means "nothing to show".
	const double fileLength = appState.getLoadedFileLengthSeconds();
	if (fileLength > 0.0) {
		const double minLength = juce::jmin(fileLength, getMinVisibleLength());
		if (newRange.getLength() < minLength)
			newRange = juce::Range<double>::withStartAndLength(newRange.getStart() + newRange.getLength() * 0.5 - minLength * 0.5, minLength);
		newRange = juce::Range<double>(0.0, fileLength).constrainRange(newRange);
	}
	else
		newRange = {};

	if (newRange == visibleRange)
		return;
	visibleRange = newRange;
	rulerComponent.setVisibleRange(visibleRange);
	overview.setVisibleRange(visibleRange);
	repaint();
}

double WaveformDisplay::getMinVisibleLength() const
{
	// One pixel per finest peak bin (16 samples); zooming further would only stretch blocks.
	return juce::jmax(LyreGlobals::MIN_VISIBLE_SECONDS,
	                  peaks.getFinestSecondsPerPixel() * static_cast<double>(juce::jmax(1.0f, plotArea.getWidth())));
}

//===================Zoom / scroll=========================================
void WaveformDisplay::zoomBy(double factor, double anchorTime)
{
	if (visibleRange.isEmpty())
		return;
	// Keep anchorTime at the same relative screen position while the range scales around it.
	const double proportion = (anchorTime - visibleRange.getStart()) / visibleRange.getLength();
	const double newLength = visibleRange.getLength() * factor;
	setVisibleRange(juce::Range<double>::withStartAndLength(anchorTime - proportion * newLength, newLength));
}

void WaveformDisplay::zoomToFit()
{
	setVisibleRange({ 0.0, appState.getLoadedFileLengthSeconds() });
}

void WaveformDisplay::scrollBy(double seconds)
{
	if (!visibleRange.isEmpty())
		setVisibleRange(visibleRange + seconds);
}

double WaveformDisplay::getZoomAnchor() const
{
	return visibleRange.contains(displayedTime) ? displayedTime : visibleRange.getStart() + visibleRange.getLength() * 0.5;
}

void WaveformDisplay::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
	if (!appState.getFileLoadedFlag() || visibleRange.isEmpty())
		return;

	if (e.mods.isCommandDown()) {
		// Cmd + wheel zooms around the mouse (around the view centre when over the overview strip).
		const bool overOverview = e.eventComponent == &overview;
		const double anchor = overOverview ? visibleRange.getStart() + visibleRange.getLength() * 0.5
		                                   : xToTime(e.position.x);
		zoomBy(std::pow(2.0, -static_cast<double>(wheel.deltaY) * LyreGlobals::WHEEL_ZOOM_SENSITIVITY), anchor);
		return;
	}

	// Plain wheel / two-finger swipe pans; horizontal motion wins when present.
	const float delta = std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? wheel.deltaX : wheel.deltaY;
	if (delta == 0.0f)
		return;
	noteManualScroll();
	scrollBy(-static_cast<double>(delta) * visibleRange.getLength() * LyreGlobals::WHEEL_SCROLL_SENSITIVITY);
}

void WaveformDisplay::mouseMagnify(const juce::MouseEvent& e, float scaleFactor)
{
	if (appState.getFileLoadedFlag() && scaleFactor > 0.0f)
		zoomBy(1.0 / scaleFactor, xToTime(e.position.x));
}

void WaveformDisplay::followPlayhead()
{
	// Keyboard scrubbing: keep the playhead in view by scrolling just enough (smooth while gliding).
	if (appController.isKeyboardScrubbing() && !visibleRange.isEmpty()
	    && visibleRange.getLength() < appState.getLoadedFileLengthSeconds()) {
		const double margin = visibleRange.getLength() * 0.1;
		if (displayedTime < visibleRange.getStart() + margin)
			setVisibleRange(visibleRange.movedToStartAt(displayedTime - margin));
		else if (displayedTime > visibleRange.getEnd() - margin)
			setVisibleRange(visibleRange.movedToEndAt(displayedTime + margin));
		return;
	}

	if (visibleRange.isEmpty() || overview.isDragging()
	    || appController.getPlaybackState() != PlaybackState::Playing
	    || appController.getPlayheadMode() != PlayheadMode::FollowingTransport
	    || visibleRange.getLength() >= appState.getLoadedFileLengthSeconds())
		return;

	switch (appController.getFollowMode()) {
		case FollowMode::page:
			// Flip to the next page once playback carries the playhead out of view
			// (Transcribe!-style; also catches loop jumps back to the start).
			if (!visibleRange.contains(displayedTime))
				setVisibleRange(visibleRange.movedToStartAt(displayedTime - visibleRange.getLength() * LyreGlobals::FOLLOW_PAGE_LEAD));
			break;
		case FollowMode::continuous:
			// Keep the playhead centred; setVisibleRange clamps at the file's ends, so near the
			// start/end the view stops and the playhead moves off-centre instead.
			setVisibleRange(visibleRange.movedToStartAt(displayedTime - visibleRange.getLength() * 0.5));
			break;
		case FollowMode::off:
			break;
	}
}

void WaveformDisplay::noteManualScroll()
{
	if (appController.getFollowMode() != FollowMode::off)
		appController.setFollowMode(FollowMode::off);
}

//===================Empty state===========================================
void WaveformDisplay::styleOpenFileButton()
{
	// Blend into the empty waveform: no fill, subtle outline, theme text colour.
	const auto text = themeSettings.getText();
	for (auto* button : { &openFileButton, &youTubeButton }) {
		button->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
		button->setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
		button->setColour(juce::TextButton::textColourOffId, text.withAlpha(0.8f));
		button->setColour(juce::TextButton::textColourOnId, text);
		button->setColour(juce::ComboBox::outlineColourId, text.withAlpha(0.25f));
		button->setMouseCursor(juce::MouseCursor::PointingHandCursor);
	}
}

void WaveformDisplay::updateEmptyState()
{
	openFileButton.setVisible(!appState.getFileLoadedFlag());
	youTubeButton.setVisible(!appState.getFileLoadedFlag());
}

void WaveformDisplay::changeListenerCallback(juce::ChangeBroadcaster* source)
{
	if (source == &appState) {
		// AppState broadcasts for any property (including theme edits), so only reset
		// the view when the loaded file actually changes - preserves zoom otherwise.
		const auto path = appState.getFileLoadedFlag() ? appState.getFilePath() : juce::String();
		if (path != visibleRangeFilePath) {
			visibleRangeFilePath = path;
			setVisibleRange({ 0.0, appState.getLoadedFileLengthSeconds() });
		}
		updateEmptyState();
	}
	repaint();
}

float WaveformDisplay::timeToX(double seconds) const
{
	return TimeAxis::timeToX(seconds, visibleRange, plotPixels());
}

//retuns the number of seconds corresponding to the location clicked
double WaveformDisplay::xToTime(float mouseX) const
{
	const double t = TimeAxis::xToTime(mouseX, visibleRange, plotPixels());
	const double clamped = juce::jlimit(visibleRange.getStart(), visibleRange.getEnd(), t);
	return juce::jlimit(0.0, juce::jmax(0.0, appState.getLoadedFileLengthSeconds() - 0.0001), clamped);
}

//===================Painting=============================================
void WaveformDisplay::paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>&)
{
	g.setColour(themeSettings.getWaveformBackground());
	g.fillPath(waveformOutline);
	g.setColour(juce::Colours::black);
	g.strokePath(waveformOutline, juce::PathStrokeType(LyreGlobals::BORDER_THICKNESS));

	g.setColour(themeSettings.getText().withAlpha(0.85f));
	g.setFont(juce::FontOptions(25.0f));
	g.drawFittedText("No File Loaded", waveformBox.toNearestInt().translated(0, -18), juce::Justification::centred, 1);
}

void WaveformDisplay::paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>&) {
	//Background=================================================
	g.setColour(themeSettings.getWaveformBackground());
	g.fillPath(waveformOutline);

	//Everything below stays inside the waveform box (never over the ruler).
	g.saveState();
	g.reduceClipRegion(waveformOutline);

	//Loop region tint, behind the waveform so the waveform stays crisp
	if (appController.hasLoopRegion() && !visibleRange.isEmpty()) {
		const auto loopColour = themeSettings.getLoopColour(appController.getLoopingFlag());
		const float x1 = timeToX(appController.getLoopStartPosition());
		const float x2 = timeToX(appController.getLoopEndPosition());
		g.setColour(loopColour.withMultipliedAlpha(0.15f));
		g.fillRect(juce::Rectangle<float>::leftTopRightBottom(x1, waveformBox.getY(), x2, waveformBox.getBottom()));
		g.setColour(loopColour.withMultipliedAlpha(0.6f));
		g.drawVerticalLine(juce::roundToInt(x1), waveformBox.getY(), waveformBox.getBottom());
		g.drawVerticalLine(juce::roundToInt(x2), waveformBox.getY(), waveformBox.getBottom());
	}

	//Drawing waveforms: one lane per channel, all over the visible time range
	const int numChannels = peaks.getNumChannels();
	if (numChannels > 0 && !visibleRange.isEmpty()) {
		const float laneHeight = plotArea.getHeight() / static_cast<float>(numChannels);
		g.setColour(themeSettings.getWaveform());
		for (int channel = 0; channel < numChannels; ++channel) {
			const auto lane = plotArea.withY(plotArea.getY() + laneHeight * static_cast<float>(channel))
			                          .withHeight(laneHeight);
			WaveformRenderer::drawPeaks(g, peaks, lane, visibleRange, channel, 0.95f); // vertical zoom, leaving some padding
		}
	}

	const auto drawMarker = [&](double seconds, float thickness) {
		if (!visibleRange.contains(seconds) && seconds != visibleRange.getEnd())
			return;
		const float x = timeToX(seconds);
		g.fillRect(juce::Rectangle<float>(x - thickness * 0.5f, waveformBox.getY(), thickness, waveformBox.getHeight()));
	};

	//Last clicked marker (only once the user has clicked somewhere)
	if (appController.getLastPlaybackPosition() >= 0) {
		g.setColour(themeSettings.getPlayhead().withHue(0.8f));
		drawMarker(appController.getLastPlaybackPosition(), static_cast<float>(LyreGlobals::PLAY_HEAD_THICKNESS - 1));
	}

	//Playhead
	g.setColour(themeSettings.getPlayhead());
	drawMarker(displayedTime, static_cast<float>(LyreGlobals::PLAY_HEAD_THICKNESS));

	g.restoreState();

	//Border last so it sits on top of the waveform and markers
	g.setColour(juce::Colours::black);
	g.strokePath(waveformOutline, juce::PathStrokeType(LyreGlobals::BORDER_THICKNESS));
}

void WaveformDisplay::mouseDown(const juce::MouseEvent& e)
{
    if (!appState.getFileLoadedFlag()) {
        return;
    }
	//break out if not using the left button to drag
	if (!e.mods.isLeftButtonDown())
		return;

	const double clickTime = xToTime((float)e.position.x);
	appController.beginMouseScrub(clickTime);
	displayedTime = appController.getVisualPlaybackPosition();
}

void WaveformDisplay::mouseDrag(const juce::MouseEvent& e) {
    if (!appState.getFileLoadedFlag()) {
        return;
    }

	if (!e.mods.isLeftButtonDown())
		return;
	if(appController.getPlayheadMode() != PlayheadMode::Scrubbing)
		return;

	auto dragTime = xToTime(e.position.x);

	appController.updateMouseScrub(dragTime);
	displayedTime = appController.getVisualPlaybackPosition();

	if (lastDragPos >= 0.00) {
		checkForPeakCrossing(lastDragPos, dragTime);
	}
	lastDragPos = dragTime;
}

void WaveformDisplay::mouseUp(const juce::MouseEvent& e)
{
    if (!appState.getFileLoadedFlag()) {
        return;
    }
	if (!e.mods.isLeftButtonDown())
		return;

	appController.endMouseScrub(xToTime(e.position.x));
}

void WaveformDisplay::requestPlayheadPosition(double timeInSeconds) {

	if (displayedTime > appState.getLoadedFileLengthSeconds())
		displayedTime = appState.getLoadedFileLengthSeconds();
	if (displayedTime < 0)
		displayedTime = 0;
	displayedTime = timeInSeconds;
}
void WaveformDisplay::onFrame(double frameTimestampSeconds) {
	appController.setScrubScale(rulerComponent.getVisibleTickStepSeconds(), visibleRange.getLength());
	appController.updateVisualPlayhead(frameTimestampSeconds);
	displayedTime = appController.getVisualPlaybackPosition();
	followPlayhead();

	const FrameState state { displayedTime, appController.getLastPlaybackPosition(),
	                         appController.getLoopStartPosition(), appController.getLoopEndPosition(),
	                         visibleRange, appController.getLoopingFlag() };
	const bool playing = appController.getPlaybackState() == PlaybackState::Playing;
	if (state == lastFrameState && !playing)
		return;
	lastFrameState = state;
	repaint();
}

//TODO REVIEW HAPTIC LOGIC, EVERYTHING IS PRETTY MUCH VIBE CODED!!!!!!
//===================Haptics-Mac==========================================
void WaveformDisplay::checkForPeakCrossing(double lastTime, double currentTime) {
	if (currentTime <= lastTime)
		return;
	constexpr float peakThreshold = 0.7f; // tweak
	constexpr int channel = 0;

	float minAmp = 0.0f, maxAmp = 0.0f;

	if (!peaks.getMinMax(channel, lastTime, currentTime, minAmp, maxAmp))
		return;

	if (maxAmp >= peakThreshold)
		tryTriggerHaptic();

}
void WaveformDisplay::tryTriggerHaptic() {
	auto now = juce::Time::getMillisecondCounter();

	constexpr juce::uint32 minIntervalMs = 100; // ~12 Hz max

	if (now - lastHapticTime < minIntervalMs)
		return;

	lastHapticTime = now;
	Haptics::tick();
}
//===================PlayHead Functions===================================
void WaveformDisplay::smoothScrub(double seconds) {
	//In case we repeat the action

	double currentTime = appController.getPlaybackPosition();

	startTime = currentTime;

	targetTime = currentTime + seconds;

	double fileLength = appState.getLoadedFileLengthSeconds();
	if (targetTime > fileLength)
		targetTime = fileLength;
	if (targetTime < 0)
		targetTime = 0;

	//setting our mode
	appController.setPlayheadMode(PlayheadMode::AnimatingSeek);


}

void WaveformDisplay::animatePlayhead(double timeToShift, double duration) {
	//if animating, may be unnecessary
	if (appController.getPlayheadMode() == PlayheadMode::AnimatingSeek)
	{
		seekProgress += timerRateHz / duration;
		seekProgress = juce::jmin(seekProgress, 1.0);

		startTime = appController.getVisualPlaybackPosition();
		targetTime = startTime + timeToShift;

		displayedTime = juce::jmap(
			seekProgress,
			startTime,
			targetTime);

		if (seekProgress >= 1.0) {
			// appController.setPlayheadMode(PlayheadMode::FollowingTransport);
		}
	}
}
