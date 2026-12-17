#include "App/MainComponent.h"

//==============================================================================

MainComponent::~MainComponent() {
//TODO check that we are cleaning everything up correctly.

	removeKeyListener(appCommandManager.getKeyMappings());

// 2. Remove change listeners (prevent callbacks to destroyed object)
    appState.removeChangeListener(this);
	appController.removeChangeListener(this);

// 3. Shutdown audio system (AudioAppComponent method)
//    This is CRITICAL - must happen before audioEngine is destroyed

// 4. Everything else (appState, audioEngine, playbackControls)
//    is destroyed automatically in reverse order of construction
}

juce::ApplicationCommandTarget* MainComponent::getNextCommandTarget() {
	return nullptr;//handling everything in main component for now, so we don't direct to the next one
}

void MainComponent::getAllCommands(juce::Array<juce::CommandID>& commands) {
	commands.add(CommandIDs::togglePlayback);
	commands.add(CommandIDs::openFile);
	commands.add(CommandIDs::closeFile);
	commands.add(CommandIDs::openFromYouTube);
	commands.add(CommandIDs::settings);
	commands.add(CommandIDs::closeApp);
    commands.add(CommandIDs::darkTheme);
    commands.add(CommandIDs::lightTheme);
    commands.add(CommandIDs::themePicker);
    commands.add(CommandIDs::zoomIn);
    commands.add(CommandIDs::zoomOut);
    commands.add(CommandIDs::zoomToFit);
    commands.add(CommandIDs::followPage);
    commands.add(CommandIDs::followContinuous);
    commands.add(CommandIDs::followOff);
    commands.add(CommandIDs::togglePiano);
    commands.add(CommandIDs::noteDetectionSettings);
    commands.add(CommandIDs::toggleDucking);
    commands.add(CommandIDs::toggleLimiter);
    commands.add(CommandIDs::toggleNeuralDetection);
    commands.add(CommandIDs::toggleStaff);
}

void MainComponent::getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo& result) {

	switch (commandID)
	{
		case togglePlayback:
			result.setInfo("Toggle Playback","Starts or stops playback","Transport",0);
			result.addDefaultKeypress(juce::KeyPress::spaceKey, 0);
			break;
		case CommandIDs::openFile:
			result.setInfo ("Open File", "Opens a file", "Transport", 0);
			result.addDefaultKeypress ('o', juce::ModifierKeys::commandModifier);
			break;
		case CommandIDs::openFromYouTube:
			result.setInfo ("Open from YouTube...", "Downloads a video's audio (cached) and opens it", "Transport", 0);
			result.addDefaultKeypress ('o', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier);
			break;
		case CommandIDs::closeFile:
			result.setInfo ("Close File", "Closes the current file", "Transport", 0);
			result.addDefaultKeypress ('w', juce::ModifierKeys::commandModifier);
			result.setActive (appController.getLoadedFileFlag());
			break;
		case CommandIDs::closeApp:
			result.setInfo ("Exit", "Closes the current app instance", "Application", 0);
			//TODO change default exit key if on windows
			result.addDefaultKeypress ('q', juce::ModifierKeys::commandModifier);
			break;
		case CommandIDs::settings:
			result.setInfo("Settings", "Open the app settings menu", "Application", 0);
            break;
        case CommandIDs::darkTheme:
            result.setInfo("Dark Theme", "Applies the dark theme", "Graphics", 0);
            break;
        case CommandIDs::lightTheme:
            result.setInfo("Light Theme", "Applies the light theme", "Graphics", 0);
            break;
        case CommandIDs::themePicker:
            result.setInfo("Theme Picker", "Opens the theme editor", "Graphics", 0);
            break;
        case CommandIDs::zoomIn:
            result.setInfo("Zoom In", "Zooms the waveform in", "View", 0);
            result.addDefaultKeypress('=', juce::ModifierKeys::commandModifier);
            break;
        case CommandIDs::zoomOut:
            result.setInfo("Zoom Out", "Zooms the waveform out", "View", 0);
            result.addDefaultKeypress('-', juce::ModifierKeys::commandModifier);
            break;
        case CommandIDs::zoomToFit:
            result.setInfo("Zoom to Fit", "Shows the whole file", "View", 0);
            result.addDefaultKeypress('0', juce::ModifierKeys::commandModifier);
            break;
        case CommandIDs::followPage:
            result.setInfo("Follow: Page", "Flip to the next page when the playhead leaves the view", "View", 0);
            result.setTicked(appController.getFollowMode() == FollowMode::page);
            break;
        case CommandIDs::followContinuous:
            result.setInfo("Follow: Cursor (centred)", "Keep the playhead centred and scroll with it", "View", 0);
            result.setTicked(appController.getFollowMode() == FollowMode::continuous);
            break;
        case CommandIDs::followOff:
            result.setInfo("Follow: Off", "Never move the view during playback", "View", 0);
            result.setTicked(appController.getFollowMode() == FollowMode::off);
            break;
        case CommandIDs::togglePiano:
            result.setInfo("Show Piano Keyboard", "Shows the keyboard with the detected notes", "View", 0);
            result.addDefaultKeypress('k', juce::ModifierKeys::commandModifier);
            result.setTicked(appController.getPianoVisible());
            break;
        case CommandIDs::noteDetectionSettings:
            result.setInfo("Note Detection Settings...", "Tune how notes are detected", "Settings", 0);
            break;
        case CommandIDs::toggleDucking:
            result.setInfo("Duck Music While Previewing Notes", "Lowers the music while a piano key sounds", "Settings", 0);
            result.setTicked(appController.getDuckingEnabled());
            break;
        case CommandIDs::toggleLimiter:
            result.setInfo("Output Limiter (Prevents Clipping)", "Keeps the output below 0 dBFS", "Settings", 0);
            result.setTicked(appController.getLimiterEnabled());
            break;
        case CommandIDs::toggleStaff:
            result.setInfo("Show Staff Notation", "Shows the detected notes on a grand staff beside the keyboard", "View", 0);
            result.setTicked(appController.getStaffVisible());
            result.setActive(appController.getPianoVisible());
            break;
        case CommandIDs::toggleNeuralDetection:
            result.setInfo("Neural Note Detection (Basic Pitch)", "Transcribes the whole file with a neural network for the keyboard", "Settings", 0);
            result.setTicked(appController.getNeuralDetection());
            result.setActive(appController.getNeuralStatus() != BasicPitch::Status::unavailable);
            break;
        default:
			break;
	}
}

bool MainComponent::perform(const juce::ApplicationCommandTarget::InvocationInfo& info) {
	if (info.commandID == togglePlayback) {

	}
	switch (info.commandID)
	{
		case CommandIDs::togglePlayback:
			appController.spaceBarPressed();
			break;
		case CommandIDs::openFile:
			appController.loadFile();
			break;
		case CommandIDs::openFromYouTube:
			openYouTubeImport();
			break;
		case CommandIDs::closeFile:
			closeFile();
			break;
		case CommandIDs::themePicker:
			openThemeEditor();
			break;
		case CommandIDs::followPage:
			appController.setFollowMode(FollowMode::page);
			break;
		case CommandIDs::followContinuous:
			appController.setFollowMode(FollowMode::continuous);
			break;
		case CommandIDs::followOff:
			appController.setFollowMode(FollowMode::off);
			break;
		case CommandIDs::togglePiano:
			appController.setPianoVisible(!appController.getPianoVisible());
			break;
		case CommandIDs::noteDetectionSettings:
			openNoteDetectionSettings();
			break;
		case CommandIDs::toggleDucking:
			appController.setDuckingEnabled(!appController.getDuckingEnabled());
			break;
		case CommandIDs::toggleLimiter:
			appController.setLimiterEnabled(!appController.getLimiterEnabled());
			break;
		case CommandIDs::toggleStaff:
			appController.setStaffVisible(!appController.getStaffVisible());
			break;
		case CommandIDs::toggleNeuralDetection:
			appController.setNeuralDetection(!appController.getNeuralDetection());
			break;
        case CommandIDs::darkTheme:
            appController.setDarkTheme();
            break;
        case CommandIDs::lightTheme:
            appController.setLightTheme();
            break;
        case CommandIDs::zoomIn:
            waveformDisplay.zoomBy(1.0 / LyreGlobals::KEY_ZOOM_STEP, waveformDisplay.getZoomAnchor());
            break;
        case CommandIDs::zoomOut:
            waveformDisplay.zoomBy(LyreGlobals::KEY_ZOOM_STEP, waveformDisplay.getZoomAnchor());
            break;
        case CommandIDs::zoomToFit:
            waveformDisplay.zoomToFit();
            break;
		case CommandIDs::closeApp:
			//mainComponent.closeFile();
			juce::JUCEApplication::getInstance()->systemRequestedQuit();
			break;
		default:
			return false;
	}
	return true;
}

//==============================================================================


void MainComponent::paint(juce::Graphics& g) {

	// (Our component is opaque, so we must completely fill the background with a solid colour)
	g.fillAll(appState.getThemeSettings().getBackground());
}

void MainComponent::updateTopBar() {
	// Empty state shows nothing here; the "Open File..." button sits in the waveform instead.
	topBar.setFileInfoText(appController.getLoadedFileFlag() ? appState.getLoadedFileName() : juce::String());
	topBar.setFollowActive(appController.getFollowMode() == FollowMode::continuous);
	topBar.setFollowEnabled(appController.getLoadedFileFlag());
}

void MainComponent::openThemeEditor() {
	auto theme = appState.getThemeSettings();
	if (themeWindow == nullptr)
		themeWindow = std::make_unique<ThemeEditorWindow>(theme);
	else {
		themeWindow->setVisible(true);
		themeWindow->toFront(true);
	}
}

void MainComponent::resized()
{
    using Track = juce::Grid::TrackInfo;
    using Fr = juce::Grid::Fr;
    using Px = juce::Grid::Px;
    constexpr int topBarHeight = 40, gap = LyreGlobals::PIANO_PANEL_GAP;
    const auto content = getLocalBounds().reduced(10);
    const bool piano = pianoPanel.isVisible();

    // User-set panel heights, shrunk (down to their minimums) when the window can't also fit the
    // waveform at its minimum height.
    int controlsHeight = appController.getControlsHeight();
    int pianoHeight = piano ? pianoPanelHeight() : 0;
    const int fixed = topBarHeight + gap + (piano ? gap : 0) + LyreGlobals::WAVEFORM_MIN_HEIGHT;
    int excess = fixed + controlsHeight + pianoHeight - content.getHeight();
    if (excess > 0 && piano) {
        const int give = juce::jmin(excess, pianoHeight - (LyreGlobals::PIANO_PANEL_MIN_HEIGHT + spectrumExtraHeight()));
        pianoHeight -= juce::jmax(0, give);
        excess -= juce::jmax(0, give);
    }
    if (excess > 0)
        controlsHeight -= juce::jmin(excess, controlsHeight - LyreGlobals::CONTROLS_MIN_HEIGHT);
    laidOutControlsHeight = appController.getControlsHeight();
    laidOutPianoHeight = pianoPanelHeight();

    juce::Grid grid;
    grid.templateColumns = { Track(Fr(1)) };
    grid.templateRows = { Track(Px(topBarHeight)), Track(Fr(1)) }; // file info, waveform (flexible)
    grid.items = { juce::GridItem(topBar), juce::GridItem(waveformDisplay) };
    if (piano) {
        grid.templateRows.add(Track(Px(gap)));
        grid.items.add(juce::GridItem());
        grid.templateRows.add(Track(Px(pianoHeight))); // piano keyboard (toggleable)
        grid.items.add(juce::GridItem(pianoPanel));
    }
    grid.templateRows.add(Track(Px(gap)));
    grid.items.add(juce::GridItem());
    grid.templateRows.add(Track(Px(controlsHeight))); // playback controls
    grid.items.add(juce::GridItem(playbackControls));
    grid.performLayout(content);

    // Resize grips fill the gaps above each panel.
    pianoResizeHandle.setVisible(piano);
    if (piano)
        pianoResizeHandle.setBounds(content.getX(), pianoPanel.getY() - gap, content.getWidth(), gap);
    controlsResizeHandle.setBounds(content.getX(), playbackControls.getY() - gap, content.getWidth(), gap);
}

void MainComponent::setUpResizeHandles()
{
    for (auto* handle : { &pianoResizeHandle, &controlsResizeHandle }) {
        handle->gripColour = appState.getThemeSettings().getText();
        addChildComponent(handle);
    }
    controlsResizeHandle.setVisible(true);
    pianoResizeHandle.setTooltip("Drag to resize the piano panel (double-click: default size)");
    controlsResizeHandle.setTooltip("Drag to resize the controls (double-click: default size)");

    // Dragging up grows the panel below the grip; the waveform gives up the space, never going
    // below its minimum height.
    const auto roomAbove = [this] { return juce::jmax(0, waveformDisplay.getHeight() - LyreGlobals::WAVEFORM_MIN_HEIGHT); };
    pianoResizeHandle.onDragStart = [this] { resizeDragStartHeight = pianoPanel.getHeight() - spectrumExtraHeight(); };
    pianoResizeHandle.onDrag = [this, roomAbove](int deltaY) {
        const int maxHeight = pianoPanel.getHeight() - spectrumExtraHeight() + roomAbove();
        appController.setPianoPanelHeight(juce::jmin(maxHeight, resizeDragStartHeight - deltaY));
        resized();
    };
    pianoResizeHandle.onReset = [this] { appController.setPianoPanelHeight(LyreGlobals::PIANO_PANEL_HEIGHT); resized(); };

    controlsResizeHandle.onDragStart = [this] { resizeDragStartHeight = playbackControls.getHeight(); };
    controlsResizeHandle.onDrag = [this, roomAbove](int deltaY) {
        // With the piano shown, the space comes from the waveform; the piano keeps its height.
        const int maxHeight = playbackControls.getHeight() + roomAbove();
        appController.setControlsHeight(juce::jmin(maxHeight, resizeDragStartHeight - deltaY));
        resized();
    };
    controlsResizeHandle.onReset = [this] { appController.setControlsHeight(LyreGlobals::CONTROLS_HEIGHT); resized(); };
}



void MainComponent::openYouTubeImport()
{
	if (youTubeWindow == nullptr)
		youTubeWindow = std::make_unique<YouTubeImportWindow>(appController, youTubeImporter);
	youTubeWindow->present();
}

void MainComponent::openNoteDetectionSettings()
{
	if (noteDetectionWindow == nullptr)
		noteDetectionWindow = std::make_unique<NoteDetectionWindow>(appState, appController);
	noteDetectionWindow->setVisible(true);
	noteDetectionWindow->toFront(true);
}

void MainComponent::parentHierarchyChanged()
{
	juce::Component::SafePointer<MainComponent> safeThis(this);

	juce::MessageManager::callAsync([safeThis]
	{
		if (safeThis != nullptr && safeThis->isShowing())
			safeThis->grabKeyboardFocus();
	});
}

void MainComponent::closeFile() {
	appController.closeFile();
}

bool MainComponent::keyPressed (const juce::KeyPress& k){

	if (k.getKeyCode() == playbackControls.getRewindKey() ||
		k.getKeyCode() == playbackControls.getFastForwardKey()) {
		return appController.keyPressHandler(k);
	}

	return false;
}

bool MainComponent::keyStateChanged(bool) {

	if (
		juce::KeyPress::isKeyCurrentlyDown(playbackControls.getRewindKey()) ||
		juce::KeyPress::isKeyCurrentlyDown(playbackControls.getFastForwardKey())) {
		appController.keyStateChanged(true);
	}
	else {
		appController.keyStateChanged(false);
	}

	return false;
}


