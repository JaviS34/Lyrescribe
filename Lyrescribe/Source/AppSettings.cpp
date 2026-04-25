#include "AppSettings.h"



//===========Constructors=====================================


//===========Value Tree Stuff ================================
void AppSettings::initializeDefaults() {

	//adding the tree to the end if it does not exist.
	if (appSettingsTree.isValid())//{DBG("Invalid Tree");}
	if ( ! appSettingsTree.getChildWithName(IDs::themeSettings).isValid())
	{
		//DBG("No tree called theme");
	appSettingsTree.addChild(juce::ValueTree(IDs::themeSettings),-1,nullptr);
	}

	//TODO move out this class and to the project class
	appSettingsTree.setProperty(IDs::fileName, "", nullptr);
	appSettingsTree.setProperty(IDs::fileLoaded, false, nullptr);
	appSettingsTree.setProperty(IDs::fileLength, 0.0, nullptr);

	//appSettingsTree.setProperty(IDs::visualPosition, 0.0, nullptr);
	//appSettingsTree.setProperty(IDs::playbackPosition, 0.0, nullptr);

	//appSettingsTree.setProperty(IDs::playbackState,(int)PlaybackState::Stopped, nullptr);

	//appSettingsTree.setProperty(IDs::playheadMode,(int)PlayheadMode::FollowingTransport, nullptr);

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





//Setters==========================================================================



void AppSettings::setLoadedFileName(juce::String name) {
	appSettingsTree.setProperty(IDs::fileName, name, nullptr);
}

void AppSettings::setFileLoadedFlag(bool flag) {
	appSettingsTree.setProperty(IDs::fileLoaded, flag, nullptr);
}

void AppSettings::setLoadedFileLength(double length) {
	appSettingsTree.setProperty(IDs::fileLength, length, nullptr);
}


void AppSettings::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
	sendChangeMessage();
}
