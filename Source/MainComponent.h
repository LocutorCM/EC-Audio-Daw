#pragma once
#include <JuceHeader.h>

class MainComponent final : public juce::AudioAppComponent,
                            private juce::ChangeListener
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    void loadAudioFile (const juce::File& file);
    void drawTrackLane (juce::Graphics& g, juce::Rectangle<int> area,
                        const juce::String& name, juce::Colour colour, int index);
    void drawMixerChannel (juce::Graphics& g, juce::Rectangle<int> area,
                           const juce::String& name, juce::Colour colour, float level);

    juce::AudioFormatManager formatManager;
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::TextButton importButton { "IMPORT AUDIO" };
    juce::TextButton playButton { "PLAY" };
    juce::TextButton stopButton { "STOP" };
    juce::TextButton recordButton { "● REC" };
    juce::Label statusLabel;
    juce::Label timeLabel;
    juce::File currentFile;
    juce::Rectangle<int> timelineBounds, mixerBounds, libraryBounds, inspectorBounds;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
