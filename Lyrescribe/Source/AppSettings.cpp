#include "AppSettings.h"



//===========Constructors=====================================


//===========Value Tree Stuff ================================
void AppSettings::initializeDefaults() {
	// Ensure theme child exists
	if (!appSettingsTree.getChildWithName(IDs::themeSettings).isValid())
		appSettingsTree.addChild(juce::ValueTree(IDs::themeSettings), -1, nullptr);

	appSettingsTree.setProperty(IDs::fileName,   "",    nullptr);
	appSettingsTree.setProperty(IDs::fileLoaded, false, nullptr);
	appSettingsTree.setProperty(IDs::fileLength, 0.0,   nullptr);
	appSettingsTree.setProperty(IDs::filePath,   "",    nullptr);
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
	return appSettingsTree[IDs::fileLoaded];
}
//TODO consider the extension and automatically detecting the format
juce::String AppSettings::getLoadedFileName() const {
	return appSettingsTree[IDs::fileName];
}

double AppSettings::getLoadedFileLengthSeconds() const {
	return appSettingsTree[IDs::fileLength];
}

juce::String AppSettings::getFilePath() const {
	return appSettingsTree[IDs::filePath];
}





//Setters==========================================================================



void AppSettings::setLoadedFileName(const juce::String& name) {
	appSettingsTree.setProperty(IDs::fileName, name, nullptr);
}

void AppSettings::setFileLoadedFlag(bool flag) {
	appSettingsTree.setProperty(IDs::fileLoaded, flag, nullptr);
}

void AppSettings::setLoadedFileLength(double length) {
	appSettingsTree.setProperty(IDs::fileLength, length, nullptr);
}

void AppSettings::setFilePath(const juce::String& path) {
	appSettingsTree.setProperty(IDs::filePath, path, nullptr);
}


void AppSettings::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& id)
{
	sendChangeMessage();
}
