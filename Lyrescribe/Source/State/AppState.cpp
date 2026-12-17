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
	appSettingsTree.setProperty(IDs::pianoVisible, false, nullptr);
	appSettingsTree.setProperty(IDs::previewVolume, 0.5f, nullptr);
	appSettingsTree.setProperty(IDs::playbackSpeed, 1.0, nullptr);
	appSettingsTree.setProperty(IDs::neuralDetection, true, nullptr);
	appSettingsTree.setProperty(IDs::duckingEnabled, true, nullptr);
	appSettingsTree.setProperty(IDs::limiterEnabled, true, nullptr);
	appSettingsTree.setProperty(IDs::notePreset, 0, nullptr);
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

bool AppState::getPianoVisible() const { return appSettingsTree[IDs::pianoVisible]; }
bool AppState::getNeuralDetection() const { return static_cast<bool>(appSettingsTree[IDs::neuralDetection]); }
void AppState::setNeuralDetection(bool enabled) { appSettingsTree.setProperty(IDs::neuralDetection, enabled, nullptr); }
double AppState::getPlaybackSpeed() const { return static_cast<double>(appSettingsTree[IDs::playbackSpeed]); }
void AppState::setPlaybackSpeed(double speed) { appSettingsTree.setProperty(IDs::playbackSpeed, juce::jlimit(0.25, 2.0, speed), nullptr); }
float AppState::getPreviewVolume() const { return static_cast<float>(appSettingsTree[IDs::previewVolume]); }
bool AppState::getDuckingEnabled() const { return appSettingsTree[IDs::duckingEnabled]; }
bool AppState::getLimiterEnabled() const { return appSettingsTree[IDs::limiterEnabled]; }
int AppState::getNotePreset() const { return appSettingsTree[IDs::notePreset]; }

void AppState::setPianoVisible(bool visible) { appSettingsTree.setProperty(IDs::pianoVisible, visible, nullptr); }
void AppState::setPreviewVolume(float volume01) { appSettingsTree.setProperty(IDs::previewVolume, juce::jlimit(0.0f, 1.0f, volume01), nullptr); }
void AppState::setDuckingEnabled(bool enabled) { appSettingsTree.setProperty(IDs::duckingEnabled, enabled, nullptr); }
void AppState::setLimiterEnabled(bool enabled) { appSettingsTree.setProperty(IDs::limiterEnabled, enabled, nullptr); }
void AppState::setNotePreset(int preset) { appSettingsTree.setProperty(IDs::notePreset, preset, nullptr); }

void AppState::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& id)
{
	sendChangeMessage();
}
