#include "AudioEngine.h"



//! [prepareToPlay]
void AudioEngine::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
}
//! [prepareToPlay]

//! [getNextAudioBlock]
void AudioEngine::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (readerSource.get() == nullptr)
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }

    AudioEngine::transportSource.getNextAudioBlock (bufferToFill);
}
//! [getNextAudioBlock]

//! [releaseResources]
void AudioEngine::releaseResources()
{
    transportSource.releaseResources();
}

/**
 *
 * @return Returns the current transport source position in seconds.
 */
double AudioEngine::getPlaybackPositionSeconds() const {
    return transportSource.getCurrentPosition();
}

/**
 *
 * @param time The time in seconds to set transport source position to.
 * @return always returns true TODO need to make that handle errors.
 */
bool AudioEngine::setPlaybackPositionSeconds(double time) {
    DBG("File length: "<< fileLengthInSeconds);
    if(time > fileLengthInSeconds) {
        time = fileLengthInSeconds;
    }

    if(time < 0) {
        time = 0;
    }
    transportSource.setPosition(time);
    return true;
}


//==============================Playback Functions=====================================


void AudioEngine::requestStart(){
    startPlayback();
}

void AudioEngine::requestStop(){
    //TODO move these checks to app controller
    stopPlayback();
}

/**
 * Requests volume change to the audio engine
 * @param requestedVolume must be a value between 0 and 200
 * else it will be coerced to that range.
 */
void AudioEngine::setVolume (const float requestedVolume)
{
    //WARNING!!!! Potential for distortion. Ensure we always subtract -6dB to have headroom.
    auto gainWanted = juce::jlimit<float> (0.0, 2.0, requestedVolume);
    float dB = juce::Decibels::gainToDecibels(gainWanted);

    //basically always running at -6db
    transportSource.setGain (juce::Decibels::decibelsToGain (dB-6.0f));
}


//===========================================

//Private functions==========================


void AudioEngine::stopPlayback(){
        transportSource.stop();
}
void AudioEngine::startPlayback() {
    //TODO this probably should be handled somewhere else
    if(appState.getFileLoadedFlag() == true)
        transportSource.start();
}



void AudioEngine::changeListenerCallback (juce::ChangeBroadcaster* source) {
    //input argument points to a change in our appState
    if (source == &transportSource) {
        //update our state
        updateTransportSourceState();
        sendChangeMessage();
    }
}

/**
 * Updates the internal parameter playing according to the actual state of the transportSource.
 */
void AudioEngine::updateTransportSourceState()
{
    if (transportSource.isPlaying()){
        playing = true;
    }
    //If NOT playing and Pausing was our previous state:
    else if (!transportSource.isPlaying() && appState.getPlaybackState() == PlaybackState::Pausing) {
        playing = false;
    }
    //If NOT playing and Stopping was our previous state:
    else if (!transportSource.isPlaying() && appState.getPlaybackState() == PlaybackState::Stopping) {
        playing = false;
    }
}


bool AudioEngine::loadFile(const juce::File &file)
{
    
    auto* reader = formatManager.createReaderFor (file);                 // [10]

    if (reader != nullptr)
    {
        auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);   // [11]
        //should handle resetting position to 0
        transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);       // [12]
        //TODO investigate release vs reset                                                     // [13]
        readerSource.reset (newSource.release());                                          // [14]
        //also need to pass to the thumbnail, this should be the only thing we need it for
        //TODO relocate this logic and get rid of having thumbnail here. This is really visuals, not audio itself
        thumbnail.setSource(new juce::FileInputSource(file));
        fileName = (file.getFileNameWithoutExtension());
        //TODO may need to consolidate these two places
        fileLengthInSeconds = transportSource.getLengthInSeconds();
        //loaded correctly
        return true;
    }
    return false;
}



