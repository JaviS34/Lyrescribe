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

double AudioEngine::getCurrentPosition(){
    return transportSource.getCurrentPosition();
}

bool AudioEngine::requestPlaybackPosition(double time) {

    if(time > fileLengthInSeconds)
        time = fileLengthInSeconds;
    if(time < 0)
        time = 0;

    transportSource.setPosition(time);
    return true;
}

//=============================================================

//pass pointer variable called source to the function
//this function must be overriden, thus name cannot be named differently!
//this function essentially tells us something in JUCE happened, a state changed
//we then just check if it's our transportsource
/*
 We need this function because we command playback to begin in the buttons' functions,
 however, until JUCE begins actual playback we won't see that in this overriden function.
 Once we do, isPlaying will be true and then we set the state to the correct thing.
 */

//mainFileState = appState.getPlaybackState()
//==============================Playback Functions=====================================

//Playback Functions ======== Requests

//Public functions===========================
/**
 * Restarts the playback back from 0.
 */
void AudioEngine::requestRestart()
{
    restartPlayback();
}
/**
 * Starts playback from current playback position.
 */
void AudioEngine::requestStart()
{
    requestPlaybackState(PlaybackState::Starting);
    //startPlayback();
}
/**
 * Stops playback without affecting current playback location.
 */
void AudioEngine::requestPause()
{
    requestPlaybackState(PlaybackState::Pausing);
    //pausePlayback();
}
/**
 * Stops playback and sets playback location to 0.
 */
void AudioEngine::requestStop(){
    if (appState.getPlaybackState() == PlaybackState::Paused){
        requestPlaybackState(PlaybackState::Stopped);
        return;
    }
    requestPlaybackState(PlaybackState::Stopping);
}

/**
 * Requests volume change to the audio engine
 * @param volume must be a value between 0 and 200
 * else it will be coerced to that range.
 */
void AudioEngine::requestVolume (double requestedVolume)
{
    float volume = float(requestedVolume);
    volume = juce::jlimit (0.0f, 200.0f, volume);

    float dB;

    if (volume <= 100.0f)
    {
        // 0 → 100 : silence → unity
        float norm = volume / 100.0f;
        dB = juce::jmap (norm, -100.0f, 0.0f);
    }
    else
    {
        // 100 → 200 : unity → boost
        float norm = (volume - 100.0f) / 100.0f;
        dB = juce::jmap (norm, 0.0f, 6.0f); // or 12.0f
    }
    //basically always running at -6db
    //transportSource.setGain (juce::Decibels::decibelsToGain (dB-6.0f));
}


//===========================================

//Private functions==========================
void AudioEngine::restartPlayback()
{
    restartRequested = true;
    //TODO this flag may be useless since audioEngine does all of the writing
    appState.setRestartPlaybackFlag(true);
    
    if(appState.getPlaybackState() == PlaybackState::Playing)
    {
        requestPlaybackState(PlaybackState::Stopping);
    }

    else
    {
        //clearing flag since we may not service it afterwards.
        restartRequested = false;
        //need to start if we're not playing since this function handles both state transitions
        //transportSource.start();
        requestPlaybackState(PlaybackState::Starting);
    }
}

void AudioEngine::pausePlayback(){
        transportSource.stop();
}
void AudioEngine::stopPlayback(){
        transportSource.stop();
}
void AudioEngine::startPlayback() {
    //TODO this probably should be handled somewhere else
    if(appState.getFileLoadedFlag() == true)
        transportSource.start();
}
/**
 * Moves the forward or backwards in time by the amount specified by secondToShift
 * @param secondsToShift the amount of second to shift in time. Negative values move backwards.
 */
void AudioEngine::requestPositionShift(double secondsToShift) {
    //TODO this could be done in the process section, deferring the call to avoid clicks and pops
    bool wasPlaying;
    //TODO need to implement only acting on the new duration after we let go of the key
    appState.getPlaybackState()==PlaybackState::Playing? wasPlaying=true : wasPlaying=false;
    if(wasPlaying) stopPlayback();
    double currentTime = transportSource.getCurrentPosition();
    double maxTime = transportSource.getLengthInSeconds();
    double newTime = currentTime + secondsToShift;

    if (newTime <0){
        newTime = 0;
    }
    if(newTime > maxTime){
        newTime = maxTime;
    }
    transportSource.setPosition(newTime);
    if(wasPlaying) requestStart();

}

void AudioEngine::changeListenerCallback (juce::ChangeBroadcaster* source) {
    //input argument points to a change in our appState
    if (source == &transportSource) {
        //update our state
        updateTransportSourceState();

        if (restartRequested && appState.getPlaybackState() == PlaybackState::Stopped) {
            restartRequested = false;
            transportSource.setPosition(0.0);
            requestPlaybackState(PlaybackState::Starting);
        }
    }
    //TODO implement a way to update based on the state
    if (source == &appState) {

    }
}
//updating our transport source state after the request has been executed
void AudioEngine::updateTransportSourceState()
{
    if (transportSource.isPlaying())
    {
        requestPlaybackState(PlaybackState::Playing);
        playing = true;
        sendChangeMessage();
    }
    //If NOT playing and Pausing was our previous state:
    else if (!transportSource.isPlaying() && appState.getPlaybackState() == PlaybackState::Pausing) {
        requestPlaybackState(PlaybackState::Paused);
        playing = false;
        sendChangeMessage();
    }

    //If NOT playing and Stopping was our previous state:
    else if (!transportSource.isPlaying() && appState.getPlaybackState() == PlaybackState::Stopping) {
        requestPlaybackState(PlaybackState::Stopped);
        playing = false;
        sendChangeMessage();
    }

}

void AudioEngine::requestPlaybackState(PlaybackState newPlaybackState)
{
    //if no file has been loaded, ignore all playback commands.
    if(appState.getFileLoadedFlag()==false){
        DBG("file not loaded\n");
        return;
    }

    if (appState.getPlaybackState() != newPlaybackState)
    {
        //different function that our outer one. Need to rename!
        appState.changePlaybackState(newPlaybackState);
        //switching our different play states
        switch (appState.getPlaybackState())
        {
            case PlaybackState::Stopped:
                //new playback position in seconds
                transportSource.setPosition(0.0);
                break;
                
            case PlaybackState::Stopping:
                //telling the transport source to stop
                if (!transportSource.isPlaying())
                {
                    // Already stopped → finalize immediately
                    appState.changePlaybackState(PlaybackState::Stopped);
                }
                else
                {
                    stopPlayback();
                }
                break;
                
            case PlaybackState::Playing:
                //nothing at the moment

                break;
                
            case PlaybackState::Starting:
                startPlayback();
                break;
                
            case PlaybackState::Pausing:
                pausePlayback();
                break;
            case PlaybackState::Paused:
                //nothing currently
                break;
        }
        
        
    }
}

/*
void AudioEngine::timerCallback()
{
    //This may just be unnecessary
    // Update playhead position while playing
    if (transportSource.isPlaying())
    {
        // Auto-stop at end of file
        if (transportSource.getCurrentPosition() >= double(transportSource.getTotalLength()) - 0.01)
        {
            stopPlayback();
        }
    }
}
 */

//simply wrapping function again
/*
void AudioEngine::setSource(  juce::PositionableAudioSource * newSource,
                             int readAheadBufferSize,
                             juce::TimeSliceThread * readAheadThread,
                             double sourceSampleRateToCorrectFor,
                             int maxNumChannels)
{
    transportSource.setSource(newSource,
              readAheadBufferSize,
              readAheadThread,
              sourceSampleRateToCorrectFor,
              maxNumChannels);
}
 */

void AudioEngine::loadFile(const juce::File &file)
{
    stopPlayback();
    auto* reader = formatManager.createReaderFor (file);                 // [10]

    if (reader != nullptr)
    {
        auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);   // [11]

        transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);       // [12]
        //TODO investigate release vs reset                                                     // [13]
        readerSource.reset (newSource.release());                                          // [14]
        //also need to pass to the thumbnail, this should be the only thing we need it for
        //TODO relocate this logic and get rid of having thumbnail here. This is really visuals, not audio itself
        thumbnail.setSource(new juce::FileInputSource(file));
        std::cout << "Loaded!";
        appState.setFileLoadedFlag(true);
        appState.setLoadedFileName(file.getFileNameWithoutExtension());
        //TODO may need to consolidate these two places
        fileLengthInSeconds = transportSource.getLengthInSeconds();
        appState.setLoadedFileLength(fileLengthInSeconds);

    }
}



