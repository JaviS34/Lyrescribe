#include "ApplicationState.h"

namespace IDs {
	const juce::Identifier appState("APP_STATE");

	const juce::Identifier fileName("fileName");
	const juce::Identifier fileLoaded("fileLoaded");
	const juce::Identifier fileLength("fileLength");
	const juce::Identifier restartRequested("restartRequested");

	const juce::Identifier visualPosition("visualPosition");
	const juce::Identifier playbackPosition("playbackPosition");

	const juce::Identifier playbackState("playbackState");
	const juce::Identifier playheadMode("playheadMode");
}

//===========Constructors=====================================
//Constructor for a fresh state
ApplicationState::ApplicationState() : appTreeState(IDs::appState) {
	initializeDefaults();
	appTreeState.addListener(this);
}

//===========Value Tree Stuff ================================
void ApplicationState::initializeDefaults() {
	appTreeState.setProperty(IDs::fileName, "", nullptr);
	appTreeState.setProperty(IDs::fileLoaded, false, nullptr);
	appTreeState.setProperty(IDs::fileLength, 0.0, nullptr);

	appTreeState.setProperty(IDs::visualPosition, 0.0, nullptr);
	appTreeState.setProperty(IDs::playbackPosition, 0.0, nullptr);

	appTreeState.setProperty(IDs::playbackState,
		(int)PlaybackState::Stopped, nullptr);

	appTreeState.setProperty(IDs::playheadMode,
		(int)PlayheadMode::FollowingTransport, nullptr);

}


//===========Transport Source Functions=======================
/*
void ApplicationState::setPlaybackState(PlaybackState newPlaybackState){
	playbackState = newPlaybackState;
	sendChangeMessage();
}

void ApplicationState::setPlayheadMode(PlayheadMode newPlayheadMode) {
	playheadMode = newPlayheadMode;
	sendChangeMessage();
}


void ApplicationState::setFileLoadedFlag(bool fileLoaded){
	fileLoadedCorrectly = fileLoaded;
	sendChangeMessage();
}
void ApplicationState::setLoadedFileName(juce::String loadedFileName) {
	//clion suggestion, not sure of how efficient it is
	fileName = std::move(loadedFileName);
	sendChangeMessage();
}
*/

//Getters==========================================================================
bool ApplicationState::getFileLoadedFlag() const {
	return appTreeState[IDs::fileLoaded];
}
//TODO consider the extension and automatically detecting the format
juce::String ApplicationState::getLoadedFileName() const {
	return appTreeState[IDs::fileName];
}

double ApplicationState::getLoadedFileLengthSeconds() const {
	return appTreeState[IDs::fileLength];
}

double ApplicationState::getPlaybackPosition() const {
	return appTreeState[IDs::playbackPosition];
}

double ApplicationState::getVisualPlaybackPosition() const {
	return appTreeState[IDs::visualPosition];
}


PlaybackState ApplicationState::getPlaybackState() const {
	return static_cast<PlaybackState>((int)appTreeState[IDs::playbackState]);
}

PlayheadMode ApplicationState::getPlayheadMode() const {
	return static_cast<PlayheadMode>((int)appTreeState[IDs::playheadMode]);
}



//Setters==========================================================================
void ApplicationState::setPlaybackState(PlaybackState newState) {
	appTreeState.setProperty(IDs::playbackState, (int)newState, nullptr);
}

void ApplicationState::setPlayheadMode(PlayheadMode newMode) {
	appTreeState.setProperty(IDs::playheadMode, (int)newMode, nullptr);
}

void ApplicationState::setPlaybackPosition(double pos) {
	appTreeState.setProperty(IDs::playbackPosition, pos, nullptr);
}

void ApplicationState::setVisualPlaybackPosition(double pos) {
	appTreeState.setProperty(IDs::visualPosition, pos, nullptr);
}

void ApplicationState::setLoadedFileName(juce::String name) {
	appTreeState.setProperty(IDs::fileName, name, nullptr);
}

void ApplicationState::setFileLoadedFlag(bool flag) {
	appTreeState.setProperty(IDs::fileLoaded, flag, nullptr);
}

void ApplicationState::setLoadedFileLength(double length) {
	appTreeState.setProperty(IDs::fileLength, length, nullptr);
}


void ApplicationState::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
	sendChangeMessage();
}
