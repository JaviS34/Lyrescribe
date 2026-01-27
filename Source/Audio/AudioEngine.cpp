#include "AudioEngine.h"

//! [prepareToPlay]
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override
    {
        transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
    }
//! [prepareToPlay]

//! [getNextAudioBlock]
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override
    {
        if (readerSource.get() == nullptr)
        {
            bufferToFill.clearActiveBufferRegion();
            return;
        }

        transportSource.getNextAudioBlock (bufferToFill);
    }
//! [getNextAudioBlock]

//! [releaseResources]
    void releaseResources() override
    {
        transportSource.releaseResources();
    }
