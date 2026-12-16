#include "UI/WaveformDisplay.h"
#include "GLOBAL_CONSTANTS.h"

//===================Layout / visible range================================
void WaveformDisplay::resized()
{
	auto area = getLocalBounds();
	// Ruler spans the full width so its border lines up with the waveform box below.
	// There's no gap: the waveform's top border is the divider, making them one panel.
	rulerComponent.setBounds(area.removeFromTop(LyreGlobals::RULER_HEIGHT));

	// Half-pixel inset so the 1px border lands on whole pixels (matches RulerComponent::getBox()).
	waveformBox = area.toFloat().reduced(0.5f);
	waveformOutline.clear();
	waveformOutline.addRoundedRectangle(waveformBox.getX(), waveformBox.getY(), waveformBox.getWidth(), waveformBox.getHeight(),
	                                    LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::WFM_CORNER_ROUNDNESS,
	                                    false, false, true, true);
	plotArea = waveformBox.reduced(LyreGlobals::WFM_PLOT_INSET_X, LyreGlobals::BORDER_THICKNESS);
}

void WaveformDisplay::setVisibleRange(juce::Range<double> newRange)
{
	// Keep the view inside the file; an empty range means "nothing to show".
	const double fileLength = appState.getLoadedFileLengthSeconds();
	if (fileLength > 0.0)
		newRange = juce::Range<double>(0.0, fileLength).constrainRange(newRange);
	else
		newRange = {};

	visibleRange = newRange;
	rulerComponent.setVisibleRange(visibleRange);
	repaint();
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

	g.setColour(themeSettings.getText());
	g.setFont(juce::FontOptions(25.0f));
	g.drawFittedText("No File Loaded", waveformBox.toNearestInt(), juce::Justification::centred, 1);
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
		const auto loopColour = themeSettings.getAccent().withMultipliedAlpha(appController.getLoopingFlag() ? 1.0f : 0.45f);
		const float x1 = timeToX(appController.getLoopStartPosition());
		const float x2 = timeToX(appController.getLoopEndPosition());
		g.setColour(loopColour.withMultipliedAlpha(0.15f));
		g.fillRect(juce::Rectangle<float>::leftTopRightBottom(x1, waveformBox.getY(), x2, waveformBox.getBottom()));
		g.setColour(loopColour.withMultipliedAlpha(0.6f));
		g.drawVerticalLine(juce::roundToInt(x1), waveformBox.getY(), waveformBox.getBottom());
		g.drawVerticalLine(juce::roundToInt(x2), waveformBox.getY(), waveformBox.getBottom());
	}

	//Drawing waveforms: one lane per channel, all over the visible time range
	const int numChannels = thumbnail.getNumChannels();
	if (numChannels > 0 && !visibleRange.isEmpty()) {
		const float laneHeight = plotArea.getHeight() / static_cast<float>(numChannels);
		g.setColour(themeSettings.getWaveform());
		for (int channel = 0; channel < numChannels; ++channel) {
			const auto lane = plotArea.withY(plotArea.getY() + laneHeight * static_cast<float>(channel))
			                          .withHeight(laneHeight);
			thumbnail.drawChannel(g, lane.toNearestInt(),
				visibleRange.getStart(), visibleRange.getEnd(),
				channel,
				0.95f); // vertical zoom, leaving some padding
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
void WaveformDisplay::timerCallback() {
	displayedTime = appController.getVisualPlaybackPosition();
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

	thumbnail.getApproximateMinMax(
		lastTime,
		currentTime,
		channel,
		minAmp,
		maxAmp
	);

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
