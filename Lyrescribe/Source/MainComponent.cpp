#include "MainComponent.h"

//==============================================================================

MainComponent::~MainComponent() {
//TODO check that we are cleaning everything up correctly.
	// juce::LookAndFeel::setDefaultLookAndFeel (nullptr);

	removeKeyListener(appCommandManager.getKeyMappings());

// 2. Remove change listeners (prevent callbacks to destroyed object)
    appSettings.removeChangeListener(this);
	appController.removeChangeListener(this);

// 3. Shutdown audio system (AudioAppComponent method)
//    This is CRITICAL - must happen before audioEngine is destroyed

// 4. Everything else (appSettings, audioEngine, playbackControls)
//    is destroyed automatically in reverse order of construction
}

juce::ApplicationCommandTarget* MainComponent::getNextCommandTarget() {
	return nullptr;//handling everything in main component for now, so we don't direct to the next one
}

void MainComponent::getAllCommands(juce::Array<juce::CommandID>& commands) {
	commands.add(CommandIDs::togglePlayback);
	commands.add(CommandIDs::openFile);
	commands.add(CommandIDs::closeFile);
	commands.add(CommandIDs::settings);
	commands.add(CommandIDs::closeApp);
    commands.add(CommandIDs::darkTheme);
    commands.add(CommandIDs::lightTheme);
    commands.add(CommandIDs::themePicker);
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
		case CommandIDs::closeFile:
			result.setInfo ("Close File", "Closes the current file", "Transport", 0);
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
		case CommandIDs::closeFile:
			//mainComponent.closeFile();
			break;
        case CommandIDs::darkTheme:
            appController.setDarkTheme();
            break;
        case CommandIDs::lightTheme:
            appController.setLightTheme();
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
	//g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
	g.fillAll(LyreGlobals::MAIN_COMP_BCK_COLOR);
	if(appController.getLoadedFileFlag()){
		topBar.setFileInfoText(appSettings.getLoadedFileName());
	}
	else{
		topBar.setFileInfoText("Select a file to display.");
	}

	/*
	g.setFont(juce::FontOptions(15.0f));//bottom txt size
	g.setColour(LyreGlobals::GENERAL_FONT_COLOR);
	// WaveformDisplay::drawContainer(g, fileInfoBounds, true);
	g.setColour(appSettings.theme.getBackground());
	g.fillRoundedRectangle(topBar.fileInfo.getBounds().toFloat(), LyreGlobals::CORNER_ROUNDNESS);

	//Font
	g.setColour(appSettings.theme.getText());
	g.setFont(juce::FontOptions(14.0f));
	if(appController.getLoadedFileFlag()){
		g.drawFittedText(appSettings.getLoadedFileName(), topBar.fileInfo.getBounds().toNearestInt(), juce::Justification::centred, 2);
	}
	else{
		g.drawFittedText("Please click the \"Open File\" button and select an audio file",
						 topBar.fileInfo.getBounds().toNearestInt(),
						 juce::Justification::centred,1);
	}
	 */
}

void MainComponent::resized()
{


    juce::Grid grid;
    using Track = juce::Grid::TrackInfo;
    using Fr = juce::Grid::Fr;
	using Px = juce::Grid::Px;
    grid.templateRows = {
            Track(Px(40)),  // file info
          //  Track(Px(20)),  // ruler (new)
            Track(Fr(12)),// waveform (flexible)
            Track(Px(80)),   // playback controls
    };
    grid.templateColumns = {
            Track(Fr(1))
    };
/*
    grid.templateRows = {
            Track(Fr(40)),  // file info
            Track(Fr(40)),  // buttons
            Track(Fr(30)),  // ruler (new)
            Track(Fr(1)),// waveform (flexible)
            Track(80),   // playback controls
    };

    grid.templateColumns = { Track(1_fr) };
*/
    grid.items = {
            juce::GridItem(topBar),
         //   juce::GridItem(rulerComponent),
            juce::GridItem(waveformDisplay),
            juce::GridItem(playbackControls)
    };
    grid.performLayout(getLocalBounds().reduced(10));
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
	//TODO find out how to properly close a file
}

/*TODO fix the calls here. Move the handler call to the keystate changed, or remove
 *TODO the keystatechanged being passed down. It prevents keyPressed from firing somehow.
 */
/*
bool MainComponent::keyPressed(const juce::KeyPress& k) {

}
*/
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
		// return playbackControls.keyStateChanged(true);
	}
	else {
		appController.keyStateChanged(false);
		//return playbackControls.keyStateChanged(false);
	}

	return false;
}

void MainComponent::timerCallback() {
	//repaint();
	//focusDebugger.repaint();
	/*
	if (!this->hasKeyboardFocus(true) && this->isVisible()) {
		this->grabKeyboardFocus();
	}
	*/
	//waveformDisplay.repaint();
   // playbackControls.repaint();

}


