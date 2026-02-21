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
    const juce::Identifier scrubDirection("scrubDirection");
}
/*
//===========Constructors=====================================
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

    appTreeState.setProperty(IDs::scrubDirection, 0, nullptr);
}
*/

//===========Transport Source Functions=======================

void ApplicationState::setPlaybackState(PlaybackState newPlaybackState){
    playbackState = newPlaybackState;
    sendChangeMessage();
}

void ApplicationState::setPlayheadMode(PlayheadMode newPlayheadMode) {
    playheadMode = newPlayheadMode;
    sendChangeMessage();
}
/**
 * Sets whether the audio engine should attempt to restart playback from the beginning.
 * @param restartFlag The value to set the flag to
 */
void ApplicationState::setRestartPlaybackFlag(bool restartFlag){
    restartRequested = restartFlag;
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
/*
//Getters
bool ApplicationState::getFileLoadedFlag() const{
    return appTreeState[IDs::fileLoaded];
}

juce::String ApplicationState::getLoadedFileName() const{
    return appTreeState[IDs::fileName];
}

double ApplicationState::getPlaybackPosition() const{
    return appTreeState[IDs::playbackPosition];
}

PlaybackState ApplicationState::getPlaybackState() const{
    return static_cast<PlaybackState>((int)appTreeState[IDs::playbackState]);
}

//Setters
void ApplicationState::setPlaybackState(PlaybackState newState){
    appTreeState.setProperty(IDs::playbackState, (int)newState, nullptr);
}

void ApplicationState::setPlaybackPosition(double pos){
    appTreeState.setProperty(IDs::playbackPosition, pos, nullptr);
}

void ApplicationState::setFileLoadedFlag(bool flag){
    appTreeState.setProperty(IDs::fileLoaded, flag, nullptr);
}

void ApplicationState::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)
{
    sendChangeMessage();
}
*/