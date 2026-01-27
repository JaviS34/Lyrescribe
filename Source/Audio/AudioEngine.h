#pragma once
#include "MainComponent.h"
#include "State/AudioState.h"


class AudioEngine : public juce::AudioAppComponent  {
    
public:
    //receving references from MainComponent
    //this method gets called, takes a reference to the audio state
    AudioEngine(AudioState& state): audioState(state){}
    //! [prepareToPlay]
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    //! [getNextAudioBlock]
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    //! [releaseResources]
    void releaseResources() override;
    

    

    
private:
    //reference to audio state from our main component
    AudioState& audioState;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)

};
