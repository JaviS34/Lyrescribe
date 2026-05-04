#include "WaveformDisplay.h"

/*
inline void WaveformDisplay::drawContainer(juce::Graphics& g, juce::Rectangle<float> bounds, bool isRounded) {
	//bounds.toFloat();
	g.saveState();
	g.setColour(LyreGlobals::WFM_BCK_COLOR);
	if (isRounded) {
		g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
		g.setColour(juce::Colours::black);
		g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);
	}
	else {
		g.fillRect(bounds);
		g.setColour(juce::Colours::black);
		g.drawRect(bounds, LyreGlobals::BORDER_THICKNESS);
	}
	g.restoreState();
	return;
}
*/

void WaveformDisplay::paintIfNoFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
	//need to convert to float for the other bounds to work since they're ints.
	auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);
	auto rulerBounds = bounds.removeFromTop(30);
	rulerComponent.setBounds(rulerBounds.toNearestInt());

	//calling function to draw since we need to reuse

	g.setColour(themeSettings.getWaveformBackground());
	//g.setColour(LyreGlobals::WFM_BCK_COLOR);
	g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
	//g.setColour(theme.waveformColor);
	g.setColour(juce::Colours::black);
	g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);

	//Font
	//g.setColour(LyreGlobals::GENERAL_FONT_COLOR);
	g.setColour(themeSettings.getText());
	g.setFont(juce::FontOptions(25.0f));
	g.drawFittedText("No File Loaded", bounds.toNearestInt(), juce::Justification::centred, 1);
}
void WaveformDisplay::paintIfFileLoaded(juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds) {
	auto bounds = thumbnailBounds.toFloat().reduced(LyreGlobals::BORDER_THICKNESS);
	auto rulerBounds = bounds.removeFromTop(30);
	rulerComponent.setBounds(rulerBounds.toNearestInt());

	//Background=================================================
	//drawContainer(g, bounds, drawRoundedCorners);
	g.setColour(themeSettings.getWaveformBackground());
	//g.setColour(LyreGlobals::WFM_BCK_COLOR);
	g.fillRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
	g.setColour(juce::Colours::black);
	g.drawRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS, LyreGlobals::BORDER_THICKNESS);

	int numWfms = thumbnail.getNumChannels();
	int areaPerWfm = (bounds.toNearestInt().getHeight()) / (numWfms);

	//Drawing waveforms==========================================
	for (int i = 0; i < numWfms; i++) {
		g.setColour(themeSettings.getWaveform());
		//g.setColour(LyreGlobals::WFM_COLOR);
		thumbnail.drawChannel(g,
			bounds.toNearestInt().
			withHeight(areaPerWfm).
			withY(areaPerWfm * (i)),
			0.0, // start time
			thumbnail.getTotalLength(), // end time
			0,  //channel num
			0.95f); // vertical zoom, leaving some padding

	}
	//=======================================Playhead===========================================
	// 
	//creating clipping path for the playhead to work with the rounded corners
	juce::Path clipPath;
	clipPath.addRoundedRectangle(bounds, LyreGlobals::WFM_CORNER_ROUNDNESS);
	g.saveState();
	g.reduceClipRegion(clipPath);

	//length in seconds
	auto audioLength = thumbnail.getTotalLength();
	auto audioPosition = displayedTime;
	//percentage of file in seconds in scaled by our width, offset by out x coordinate
	auto drawPosition = (audioPosition / audioLength) * thumbnailBounds.getWidth()
		+ thumbnailBounds.getX();
	playHeadArea = {
		int(drawPosition),
		thumbnailBounds.getY(),
		LyreGlobals::PLAY_HEAD_THICKNESS,
		thumbnailBounds.getHeight() };
	//g.drawLine(drawPosition, float(thumbnailBounds.getY()), drawPosition + 5, (float) thumbnailBounds.getBottom(),2.0f);


	//===================================Last clicked marker ================================
	g.setColour(themeSettings.getPlayhead());
	g.fillRect(thumbnailBounds.getIntersection(playHeadArea).toFloat());
	auto lastPlayHeadAreaDrawPos = (appController.getLastPlaybackPosition() / audioLength) * thumbnailBounds.getWidth();
	//if the user hasn't clicked anywhere, don't draw
	if (appController.getLastPlaybackPosition() >= 0){
	lastPlayHeadArea = {
		static_cast<int>(lastPlayHeadAreaDrawPos),
		thumbnailBounds.getY(),
		static_cast<int>(LyreGlobals::PLAY_HEAD_THICKNESS - 1),
		thumbnailBounds.getHeight(),
	};
	g.setColour(themeSettings.getPlayhead().withHue(0.8f));
	g.fillRect(thumbnailBounds.getIntersection(lastPlayHeadArea).toFloat());
	}

	//need to restore the original clip region
	g.restoreState();

}


//retuns the number of seconds corresponding to the location clicked
double WaveformDisplay::xToTime(float mouseX) const {

	auto bounds = getLocalBounds().toFloat();
	auto proportion =
		(mouseX - bounds.getX()) / bounds.getWidth();
	proportion = juce::jlimit(0.0f, 1.0f, proportion);
    //DBG(thumbnail.getTotalLength());
	return juce::jlimit<double>(0,appController.getLoadedFileLengthSeconds()-0.0001,(proportion * thumbnail.getTotalLength()));
}

void WaveformDisplay::mouseDown(const juce::MouseEvent& e)
{
    if (!appSettings.getFileLoadedFlag()) {
        return;
    }
	//break out if not using the left button to drag
	if (!e.mods.isLeftButtonDown())
		return;

	const double clickTime = xToTime((float)e.position.x);
	appController.setLastPlaybackPosition(xToTime(e.position.x));

	wasPlaying = (appController.getPlaybackState() == PlaybackState::Playing);

	if (wasPlaying)
		appController.pausePlayback();

	appController.setPlayheadMode(PlayheadMode::Scrubbing);
	appController.setVisualPlaybackPosition(clickTime);
	displayedTime = appController.getVisualPlaybackPosition();
}

void WaveformDisplay::mouseDrag(const juce::MouseEvent& e) {
    if (!appSettings.getFileLoadedFlag()) {
        return;
    }

	if (!e.mods.isLeftButtonDown())
		return;
	if(appController.getPlayheadMode() != PlayheadMode::Scrubbing)
		return;

		//TODO check that dragging without explicitly pausing here won't break out pause while dragging logic.
	auto dragTime = xToTime(e.position.x);
	
	appController.setVisualPlaybackPosition(dragTime);
	displayedTime = appController.getVisualPlaybackPosition();

	if (lastDragPos >= 0.00) {
		checkForPeakCrossing(lastDragPos, dragTime);
	}
	lastDragPos = dragTime;
}

void WaveformDisplay::mouseUp(const juce::MouseEvent& e)
{
    if (!appSettings.getFileLoadedFlag()) {
        return;
    }
	if (!e.mods.isLeftButtonDown())
		return;

	appController.setPlayheadMode(PlayheadMode::FollowingTransport);

	if (wasPlaying)
	{
		wasPlaying = false;
		appController.startPlayback();
	}
	appController.setLastPlaybackPosition(xToTime(e.position.x));
}

void WaveformDisplay::requestPlayheadPosition(double timeInSeconds) {

	if (displayedTime > appSettings.getLoadedFileLengthSeconds())
		displayedTime = appSettings.getLoadedFileLengthSeconds();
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
	//isAnimatingSeek = true;
	//In case we repeat the action

	double currentTime = appController.getPlaybackPosition();

	startTime = currentTime;

	targetTime = currentTime + seconds;

	double fileLength = appSettings.getLoadedFileLengthSeconds();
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


double WaveformDisplay::timeToX(double t) const
{
	auto visibleTimeRange = appController.getLoadedFileLengthSeconds();
	return (t - 0) / visibleTimeRange * getWidth();
}

double WaveformDisplay::xToTime(double x) const
{
	auto visibleTimeRange = appController.getLoadedFileLengthSeconds();
	return startTime + (x / getWidth()) * visibleTimeRange;
}

juce::String formatTime(double seconds){
	int mins = (int)(seconds / 60.0);
	int secs = (int)seconds % 60;

	return juce::String::formatted("%d:%02d", mins, secs);
}
