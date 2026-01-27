#include "MainComponent.h"


class LyreAudioEngine : public juce::AudioAppComponent {
    
public:
    //! [prepareToPlay]
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    //! [getNextAudioBlock]
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    //! [releaseResources]
    void releaseResources() override;

}
