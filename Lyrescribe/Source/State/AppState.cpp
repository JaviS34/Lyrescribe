#include "State/AppState.h"



//===========Constructors=====================================


//===========Value Tree Stuff ================================
void AppState::initializeDefaults() {
	// Ensure theme child exists
	if (!appSettingsTree.getChildWithName(IDs::themeSettings).isValid())
		appSettingsTree.addChild(juce::ValueTree(IDs::themeSettings), -1, nullptr);

	appSettingsTree.setProperty(IDs::fileName,   "",    nullptr);
	appSettingsTree.setProperty(IDs::fileLoaded, false, nullptr);
	appSettingsTree.setProperty(IDs::fileLength, 0.0,   nullptr);
	appSettingsTree.setProperty(IDs::filePath,   "",    nullptr);
	appSettingsTree.setProperty(IDs::followMode, static_cast<int>(FollowMode::page), nullptr);
}


//Getters==========================================================================
bool AppState::getFileLoadedFlag() const {
	return appSettingsTree[IDs::fileLoaded];
}
//TODO consider the extension and automatically detecting the format
juce::String AppState::getLoadedFileName() const {
	return appSettingsTree[IDs::fileName];
}

double AppState::getLoadedFileLengthSeconds() const {
	return appSettingsTree[IDs::fileLength];
}

juce::String AppState::getFilePath() const {
	return appSettingsTree[IDs::filePath];
}


//Setters==========================================================================

void AppState::setLoadedFileName(const juce::String& name) {
	appSettingsTree.setProperty(IDs::fileName, name, nullptr);
}

void AppState::setFileLoadedFlag(bool flag) {
	appSettingsTree.setProperty(IDs::fileLoaded, flag, nullptr);
}

void AppState::setLoadedFileLength(double length) {
	appSettingsTree.setProperty(IDs::fileLength, length, nullptr);
}

void AppState::setFilePath(const juce::String& path) {
	appSettingsTree.setProperty(IDs::filePath, path, nullptr);
}


FollowMode AppState::getFollowMode() const {
	return static_cast<FollowMode>(static_cast<int>(appSettingsTree[IDs::followMode]));
}

void AppState::setFollowMode(FollowMode mode) {
	appSettingsTree.setProperty(IDs::followMode, static_cast<int>(mode), nullptr);
}

void AppState::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& id)
{
	sendChangeMessage();
}
