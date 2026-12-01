#pragma once
#include <JuceHeader.h>
#include <memory>
#include <vector>
#include <atomic>
#include <array>
#include <algorithm>

class MainComponent final : public juce::AudioAppComponent, private juce::Timer
{
    class InputCaptureCallback final : public juce::AudioIODeviceCallback
    {
    public:
        std::atomic<juce::AudioFormatWriter::ThreadedWriter*> writer { nullptr };
        std::array<std::atomic<juce::AudioFormatWriter::ThreadedWriter*>, 8> channelWriters {};
        std::atomic<bool> monitorEnabled { false };
        void audioDeviceIOCallbackWithContext(const float* const* input, int inputChannels,
            float* const* outputChannelData, int numOutputChannels, int samples, const juce::AudioIODeviceCallbackContext&) override
        {
            auto* active = writer.load(std::memory_order_relaxed);
            if (inputChannels <= 0 || input == nullptr) return;
            int firstValid = -1;
            for (int ch = 0; ch < inputChannels; ++ch)
                if (input[ch] != nullptr) { firstValid = ch; break; }
            if (firstValid < 0) return;
            const float* channels[2] { input[firstValid],
                inputChannels > firstValid + 1 && input[firstValid + 1] != nullptr ? input[firstValid + 1] : input[firstValid] };
            if (active != nullptr) active->write(channels, samples);
            for (int ch = 0; ch < juce::jmin(inputChannels, 8); ++ch)
                if (input[ch] != nullptr)
                    if (auto* channelWriter = channelWriters[(size_t)ch].load(std::memory_order_relaxed))
                    { const float* mono[1] { input[ch] }; channelWriter->write(mono, samples); }
            if (monitorEnabled.load(std::memory_order_relaxed) && outputChannelData != nullptr)
            {
                const int channelsToMonitor = juce::jmin(2, numOutputChannels);
                for (int ch = 0; ch < channelsToMonitor; ++ch)
                    if (outputChannelData[ch] != nullptr)
                    {
                        const float* source = input[juce::jmin(ch, inputChannels - 1)];
                        if (source != nullptr)
                            for (int i = 0; i < samples; ++i)
                                outputChannelData[ch][i] += source[i] * 0.5f;
                    }
            }
        }
        void audioDeviceAboutToStart(juce::AudioIODevice*) override {}
        void audioDeviceStopped() override {}
    };
public:
    MainComponent();
    ~MainComponent() override;
    void prepareToPlay (int, double) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo&) override;
    void releaseResources() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void scanPlugins();
    void pluginSlotChanged (int slot, int itemId);
    void openPluginEditor (int slot);
    void movePluginSlot (int slot, int direction);
    bool keyPressed (const juce::KeyPress&) override;
    void removeSelectedTrack();
    void refreshPluginSlotsForSelectedTrack();
    void refreshTrackAuxControls();
private:
    struct Track
    {
        juce::File file;
        juce::String name;
        juce::Colour colour;
        std::unique_ptr<juce::AudioFormatReaderSource> source;
        juce::AudioTransportSource transport;
        std::vector<float> peaks;
        std::vector<std::pair<juce::int64, float>> gainAutomation;
        std::vector<std::pair<juce::int64, float>> panAutomation;
        juce::int64 fadeInSamples = 0, fadeOutSamples = 0;
        int auxBus = 0;
        float auxSend = 0.0f;
        juce::int64 timelineStartSamples = 0, trimStartSamples = 0, trimEndSamples = 0;
        bool timelineStarted = false;
        std::array<std::unique_ptr<juce::AudioPluginInstance>, 10> plugins;
        // Keep editor windows attached to their owning track and insert.
        std::array<std::unique_ptr<juce::DocumentWindow>, 10> pluginWindows;
        std::array<std::atomic<bool>, 10> pluginBypassed {};
        std::array<int, 10> pluginSelection{};
        Track() { pluginSelection.fill(1); }
        float gain = 0.8f, pan = 0.0f;
        std::atomic<float> meterPeak { -100.0f };
        bool mute = false, solo = false;
    };
    void timerCallback() override;
    void importFiles();
    void addFile(const juce::File&);
    void exportMix();
    void saveSession();
    void loadSession();
    void beginRecording();
    void finishRecording();
    void stopAll();
    void setStatus(const juce::String&);
    void drawTrack(juce::Graphics&, juce::Rectangle<int>, int);
    juce::AudioFormatManager formats;
    std::vector<std::unique_ptr<Track>> tracks;
    juce::AudioBuffer<float> scratch;
    std::array<juce::AudioBuffer<float>, 4> auxBuffers;
    std::array<float, 4> auxReturnGain {{ 1.0f, 1.0f, 1.0f, 1.0f }};
    juce::dsp::Limiter<float> masterLimiter;
    std::atomic<bool> masterLimiterEnabled { true };
    std::atomic<float> masterCeilingDb { -1.0f };
    std::atomic<float> masterPeakDb { -100.0f };
    juce::TimeSliceThread recordingThread { "EC Audio Recording Writer" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> inputRecordingWriter;
    InputCaptureCallback inputCaptureCallback;
    juce::TextButton audioSettingsButton { "AUDIO SETUP" }, inputMonitorButton { "MONITOR OFF" }, punchInButton { "PUNCH IN" };
    std::unique_ptr<juce::DocumentWindow> audioSettingsWindow;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> recordingWriter;
    std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeRecordingWriter { nullptr };
    bool recording = false;
    bool recordingPunchIn = false;
    juce::int64 punchInStartSamples = 0;
    juce::File activeVocalRecordingFile;
    std::array<std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter>, 8> channelRecordingWriters;
    std::array<juce::File, 8> channelRecordingFiles;
    juce::TextButton importButton{"Import"}, addTrackButton{"+ Track"}, saveSessionButton{"Save"}, loadSessionButton{"Open"}, playButton{"▶"}, stopButton{"■"}, recordButton{"●"}, exportButton{"Export"};
    juce::Label statusLabel, tempoLabel, brandLabel, pluginCountLabel;
    juce::TextButton scanPluginsButton { "SCAN PLUGINS" };
    juce::ComboBox auxBusSelector;
    juce::Slider auxSendSlider, masterCeilingSlider, fadeInSlider, fadeOutSlider;
    juce::Label auxSendLabel, masterMeterLabel, fadeInLabel, fadeOutLabel;
    juce::TextButton masterLimiterButton { "LIMITER ON" };
    std::array<std::unique_ptr<juce::ComboBox>, 10> pluginSlots;
    std::array<std::unique_ptr<juce::TextButton>, 10> pluginEditButtons;
    std::array<std::unique_ptr<juce::TextButton>, 10> pluginBypassButtons;
    std::array<std::unique_ptr<juce::TextButton>, 10> pluginUpButtons;
    std::array<std::unique_ptr<juce::TextButton>, 10> pluginDownButtons;
    juce::AudioPluginFormatManager pluginFormats;
    juce::KnownPluginList knownPlugins;
    juce::Array<juce::PluginDescription> pluginDescriptions;

    juce::CriticalSection pluginLock;
    double sampleRate = 44100.0;
    bool isPlaying = false;
    int selectedTrack = 0;
    int draggingMixerTrack = -1;
    int timelineDragTrack = -1, timelineDragMode = 0, timelineDragStartX = 0;
    juce::int64 timelineDragOriginal = 0, timelineDragOriginalEnd = 0;
    juce::int64 playhead = 0;
    juce::Rectangle<int> timelineArea, mixerArea, libraryArea, inspectorArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
