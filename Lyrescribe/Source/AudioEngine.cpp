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

//=============================================================
/*
Pass pointer variable called source to the function
this function must be overriden, thus name cannot be named differently!
this function essentially tells us something in JUCE happened, a state changed
we then just check if it's our transportsource
*/
/*
 We need this function because we command playback to begin in the buttons' functions,
 however, until JUCE begins actual playback we won't see that in this overriden function.
 Once we do, isPlaying will be true and then we set the state to the correct thing.
 */

//==============================Playback Functions=====================================

//Public functions===========================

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
    /*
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
    */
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
/**
 * Moves the forward or backwards in time by the amount specified by secondToShift
 * @param secondsToShift the amount of second to shift in time. Negative values move backwards.
 */
/*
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
*/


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
/*
void AudioEngine::rrequestPlaybackState(PlaybackState newPlaybackState)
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
*/

/*
void AudioEngine::timerCallback()
{
    //This may just be unnecessary
    // Update playhead position while playing
    if (transportSource.isPlaying())
    {
        // Auto-stop at end of file
        if (transportSource.getPlaybackPositionSeconds() >= double(transportSource.getTotalLength()) - 0.01)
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

bool AudioEngine::loadFile(const juce::File &file)
{
    if (appState.getPlaybackState()==PlaybackState::Playing) {
        stopPlayback();
    }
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



