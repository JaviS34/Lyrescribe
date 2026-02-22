#include "AppSettings.h"

namespace IDs {
	const juce::Identifier appState("APP_STATE");

	const juce::Identifier fileName("fileName");
	const juce::Identifier fileLoaded("fileLoaded");
	const juce::Identifier fileLength("fileLength");


	//const juce::Identifier visualPosition("visualPosition");
	//const juce::Identifier playbackPosition("playbackPosition");

	//const juce::Identifier playbackState("playbackState");
	//const juce::Identifier playheadMode("playheadMode");
}

//===========Constructors=====================================
//Constructor for a fresh state
AppSettings::AppSettings() : appTreeState(IDs::appState) {
	initializeDefaults();
	appTreeState.addListener(this);
}

//===========Value Tree Stuff ================================
void AppSettings::initializeDefaults() {
	appTreeState.setProperty(IDs::fileName, "", nullptr);
	appTreeState.setProperty(IDs::fileLoaded, false, nullptr);
	appTreeState.setProperty(IDs::fileLength, 0.0, nullptr);

	//appTreeState.setProperty(IDs::visualPosition, 0.0, nullptr);
	//appTreeState.setProperty(IDs::playbackPosition, 0.0, nullptr);

	//appTreeState.setProperty(IDs::playbackState,(int)PlaybackState::Stopped, nullptr);

	//appTreeState.setProperty(IDs::playheadMode,(int)PlayheadMode::FollowingTransport, nullptr);

}


//===========Transport Source Functions=======================
/*
void AppSettings::setPlaybackState(PlaybackState newPlaybackState){
	playbackState = newPlaybackState;
	sendChangeMessage();
}

void AppSettings::setPlayheadMode(PlayheadMode newPlayheadMode) {
	playheadMode = newPlayheadMode;
	sendChangeMessage();
}


void AppSettings::setFileLoadedFlag(bool fileLoaded){
	fileLoadedCorrectly = fileLoaded;
	sendChangeMessage();
}
void AppSettings::setLoadedFileName(juce::String loadedFileName) {
	//clion suggestion, not sure of how efficient it is
	fileName = std::move(loadedFileName);
	sendChangeMessage();
}
*/

//Getters==========================================================================
bool AppSettings::getFileLoadedFlag() const {
	return appTreeState[IDs::fileLoaded];
}
//TODO consider the extension and automatically detecting the format
juce::String AppSettings::getLoadedFileName() const {
	return appTreeState[IDs::fileName];
}

double AppSettings::getLoadedFileLengthSeconds() const {
	return appTreeState[IDs::fileLength];
}





//Setters==========================================================================



void AppSettings::setLoadedFileName(juce::String name) {
	appTreeState.setProperty(IDs::fileName, name, nullptr);
}

void AppSettings::setFileLoadedFlag(bool flag) {
	appTreeState.setProperty(IDs::fileLoaded, flag, nullptr);
}

void AppSettings::setLoadedFileLength(double length) {
	appTreeState.setProperty(IDs::fileLength, length, nullptr);
}


void AppSettings::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
	sendChangeMessage();
}
