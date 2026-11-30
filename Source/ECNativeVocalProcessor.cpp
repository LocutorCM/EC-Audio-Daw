#include "ECNativeVocalProcessor.h"
#include <cmath>
#include <vector>

namespace {
class ECNativeEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ECNativeEditor(ECNativeVocalProcessor& p) : AudioProcessorEditor(p), processor(p)
    {
        const auto name = processor.getName();
        if (name.containsIgnoreCase("Equalizer"))
        {
            addControl("LOW CUT", "lowCut"); addControl("LOW", "lowGain");
            addControl("MID FREQ", "midFreq"); addControl("MID GAIN", "midGain");
            addControl("MID Q", "midQ"); addControl("HIGH", "highGain");
            addControl("HIGH CUT", "highCut"); addControl("MIX", "mix");
        }
        else if (name.containsIgnoreCase("Compressor"))
        {
            addControl("THRESHOLD", "threshold"); addControl("RATIO", "ratio");
            addControl("ATTACK", "attack"); addControl("RELEASE", "release");
            addControl("MAKEUP", "makeup"); addControl("MIX", "mix");
        }
        else if (name.containsIgnoreCase("De-Esser"))
        {
            addControl("FREQUENCY", "frequency"); addControl("THRESHOLD", "threshold");
            addControl("REDUCTION", "reduction"); addControl("ATTACK", "attack");
            addControl("RELEASE", "release"); addControl("MIX", "mix");
        }
        else if (name.containsIgnoreCase("Saturator"))
        {
            addControl("DRIVE", "drive"); addControl("BIAS", "bias");
            addControl("OUTPUT", "output"); addControl("MIX", "mix");
        }
        else if (name.containsIgnoreCase("Reverb"))
        {
            addControl("ROOM", "room"); addControl("DAMPING", "damping");
            addControl("WIDTH", "width"); addControl("WET", "wet");
            addControl("MIX", "mix");
        }
        else if (name.containsIgnoreCase("Delay"))
        {
            addControl("TIME", "time"); addControl("FEEDBACK", "feedback");
            addControl("STEREO", "pingPong"); addControl("MIX", "mix");
        }

        setSize(760, 290);
        title.setText(name, juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));
        title.setColour(juce::Label::textColourId, juce::Colour(0xffeaf5ff));
        addAndMakeVisible(title);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff0b111b));
        juce::ColourGradient glow(juce::Colour(0xff15263a), 0.0f, 0.0f,
                                  juce::Colour(0xff0b111b), (float)getWidth(), (float)getHeight(), false);
        g.setGradientFill(glow);
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(8), 10.0f);
        g.setColour(juce::Colour(0xff28c7df));
        g.fillRoundedRectangle(18.0f, 17.0f, 4.0f, 40.0f, 2.0f);
        g.setColour(juce::Colour(0xff26394e));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8), 10.0f, 1.0f);
    }

    void resized() override
    {
        title.setBounds(34, 18, getWidth() - 54, 36);
        const int count = juce::jmax(1, controlCount);
        const int available = getWidth() - 36;
        const int width = available / count;
        for (int i = 0; i < controlCount; ++i)
        {
            const int x = 18 + i * width;
            labels[(size_t)i].setBounds(x, 70, width - 4, 24);
            sliders[(size_t)i].setBounds(x, 93, width - 4, 165);
        }
    }

private:
    void addControl(const juce::String& label, const juce::String& id)
    {
        const auto index = (size_t)controlCount++;
        labels[index].setText(label, juce::dontSendNotification);
        labels[index].setJustificationType(juce::Justification::centred);
        labels[index].setColour(juce::Label::textColourId, juce::Colour(0xff9aabc0));
        labels[index].setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        addAndMakeVisible(labels[index]);
        sliders[index].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        sliders[index].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 19);
        sliders[index].setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff28c7df));
        sliders[index].setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffeaf5ff));
        addAndMakeVisible(sliders[index]);
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, id, sliders[index]));
    }

    ECNativeVocalProcessor& processor;
    juce::Label title;
    std::array<juce::Label, 8> labels;
    std::array<juce::Slider, 8> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    int controlCount = 0;
};
}

ECNativeVocalProcessor::ECNativeVocalProcessor()
: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
  parameters(*this, nullptr, "EC_PARAMS", createParameters()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ECNativeVocalProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    // Keep the original IDs so old EC Audio sessions and presets remain loadable.
    p.add(std::make_unique<juce::AudioParameterFloat>("amount", "Amount", 0.0f, 1.0f, 0.5f));
    p.add(std::make_unique<juce::AudioParameterFloat>("tone", "Tone", 20.0f, 20000.0f, 12000.0f));
    p.add(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 0.0f, 1.0f, 1.0f));

    const juce::String name = JucePlugin_Name;
    auto add = [&p](const char* id, const char* label, float low, float high, float initial)
    {
        p.add(std::make_unique<juce::AudioParameterFloat>(id, label, low, high, initial));
    };
    if (name.containsIgnoreCase("Equalizer"))
    {
        add("lowCut", "Low Cut", 20.0f, 500.0f, 30.0f);
        add("lowGain", "Low Gain", -12.0f, 12.0f, 0.0f);
        add("midFreq", "Mid Frequency", 100.0f, 10000.0f, 1000.0f);
        add("midGain", "Mid Gain", -12.0f, 12.0f, 0.0f);
        add("midQ", "Mid Q", 0.2f, 8.0f, 1.0f);
        add("highGain", "High Gain", -12.0f, 12.0f, 0.0f);
        add("highCut", "High Cut", 2000.0f, 20000.0f, 19000.0f);
    }
    else if (name.containsIgnoreCase("Compressor"))
    {
        add("threshold", "Threshold", -60.0f, 0.0f, -18.0f);
        add("ratio", "Ratio", 1.0f, 20.0f, 4.0f);
        add("attack", "Attack", 0.1f, 100.0f, 10.0f);
        add("release", "Release", 10.0f, 1000.0f, 120.0f);
        add("makeup", "Makeup", 0.0f, 18.0f, 0.0f);
    }
    else if (name.containsIgnoreCase("De-Esser"))
    {
        add("frequency", "Frequency", 2000.0f, 12000.0f, 6500.0f);
        add("threshold", "Threshold", -60.0f, 0.0f, -24.0f);
        add("reduction", "Reduction", 0.0f, 18.0f, 6.0f);
        add("attack", "Attack", 0.1f, 30.0f, 3.0f);
        add("release", "Release", 10.0f, 300.0f, 100.0f);
    }
    else if (name.containsIgnoreCase("Saturator"))
    {
        add("drive", "Drive", 1.0f, 20.0f, 3.0f);
        add("bias", "Bias", -0.5f, 0.5f, 0.0f);
        add("output", "Output", -18.0f, 6.0f, 0.0f);
    }
    else if (name.containsIgnoreCase("Reverb"))
    {
        add("room", "Room", 0.0f, 1.0f, 0.45f);
        add("damping", "Damping", 0.0f, 1.0f, 0.4f);
        add("width", "Width", 0.0f, 1.0f, 1.0f);
        add("wet", "Wet", 0.0f, 1.0f, 0.25f);
    }
    else if (name.containsIgnoreCase("Delay"))
    {
        add("time", "Time", 30.0f, 1200.0f, 320.0f);
        add("feedback", "Feedback", 0.0f, 0.9f, 0.28f);
        add("pingPong", "Stereo", 0.0f, 1.0f, 0.0f);
    }
    return p;
}

void ECNativeVocalProcessor::prepareToPlay(double rate, int block)
{
    currentRate = rate;
    juce::dsp::ProcessSpec spec { rate, (juce::uint32)block, (juce::uint32)getTotalNumOutputChannels() };
    eqLowCut.prepare(spec); eqLowShelf.prepare(spec); eqMidPeak.prepare(spec);
    eqHighShelf.prepare(spec); eqHighCut.prepare(spec);
    compressor.prepare(spec); reverb.prepare(spec); delay.prepare(spec);
    delay.setMaximumDelayInSamples((int)(rate * 1.5));
    delay.reset();
    dryBuffer.setSize(getTotalNumOutputChannels(), block, false, false, true);
    deEsserEnvelope.fill(0.0f);
    deEsserLowpass.fill(0.0f);
}

void ECNativeVocalProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();
    const auto value = [this](const char* id, float fallback)
    {
        if (auto* parameter = parameters.getRawParameterValue(id))
            return parameter->load(std::memory_order_relaxed);
        return fallback;
    };
    const float mix = juce::jlimit(0.0f, 1.0f, value("mix", 1.0f));
    if (dryBuffer.getNumChannels() != channels || dryBuffer.getNumSamples() < samples)
        dryBuffer.setSize(channels, samples, true, true, true);
    for (int ch = 0; ch < channels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, samples);

    const juce::String name = JucePlugin_Name;
    if (name.containsIgnoreCase("Equalizer"))
    {
        const float nyquist = (float)(currentRate * 0.48);
        eqLowCut.state = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentRate,
            juce::jlimit(20.0f, nyquist, value("lowCut", 30.0f)));
        eqLowShelf.state = juce::dsp::IIR::Coefficients<float>::makeLowShelf(currentRate, 160.0,
            0.707f, juce::Decibels::decibelsToGain(value("lowGain", 0.0f)));
        eqMidPeak.state = juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentRate,
            juce::jlimit(100.0f, nyquist, value("midFreq", 1000.0f)),
            value("midQ", 1.0f), juce::Decibels::decibelsToGain(value("midGain", 0.0f)));
        eqHighShelf.state = juce::dsp::IIR::Coefficients<float>::makeHighShelf(currentRate, 8000.0,
            0.707f, juce::Decibels::decibelsToGain(value("highGain", 0.0f)));
        eqHighCut.state = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentRate,
            juce::jlimit(1000.0f, nyquist, value("highCut", 19000.0f)));
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        eqLowCut.process(context); eqLowShelf.process(context); eqMidPeak.process(context);
        eqHighShelf.process(context); eqHighCut.process(context);
    }
    else if (name.containsIgnoreCase("Compressor"))
    {
        compressor.setThreshold(value("threshold", -18.0f));
        compressor.setRatio(value("ratio", 4.0f));
        compressor.setAttack(value("attack", 10.0f));
        compressor.setRelease(value("release", 120.0f));
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        compressor.process(context);
        const float makeup = juce::Decibels::decibelsToGain(value("makeup", 0.0f));
        buffer.applyGain(makeup);
    }
    else if (name.containsIgnoreCase("De-Esser"))
    {
        const float frequency = juce::jlimit(1000.0f, (float)(currentRate * 0.45), value("frequency", 6500.0f));
        const float lowpassCoefficient = std::exp(-juce::MathConstants<float>::twoPi * frequency / (float)currentRate);
        const float attackCoefficient = std::exp(-1.0f / (0.001f * value("attack", 3.0f) * (float)currentRate));
        const float releaseCoefficient = std::exp(-1.0f / (0.001f * value("release", 100.0f) * (float)currentRate));
        const float threshold = juce::Decibels::decibelsToGain(value("threshold", -24.0f));
        const float maximumReduction = value("reduction", 6.0f);
        for (int ch = 0; ch < juce::jmin(2, channels); ++ch)
        {
            float envelope = deEsserEnvelope[(size_t)ch];
            float lowpass = deEsserLowpass[(size_t)ch];
            for (int i = 0; i < samples; ++i)
            {
                const float input = buffer.getSample(ch, i);
                lowpass = (1.0f - lowpassCoefficient) * input + lowpassCoefficient * lowpass;
                const float sibilance = input - lowpass;
                const float magnitude = std::abs(sibilance);
                const float coefficient = magnitude > envelope ? attackCoefficient : releaseCoefficient;
                envelope = coefficient * envelope + (1.0f - coefficient) * magnitude;
                const float over = juce::jlimit(0.0f, 1.0f, (envelope - threshold) / juce::jmax(0.001f, 1.0f - threshold));
                const float reductionDb = maximumReduction * over;
                const float gain = juce::Decibels::decibelsToGain(-reductionDb);
                buffer.setSample(ch, i, lowpass + sibilance * gain);
            }
            deEsserEnvelope[(size_t)ch] = envelope;
            deEsserLowpass[(size_t)ch] = lowpass;
        }
    }
    else if (name.containsIgnoreCase("Saturator"))
    {
        const float drive = value("drive", 3.0f);
        const float bias = value("bias", 0.0f);
        const float output = juce::Decibels::decibelsToGain(value("output", 0.0f));
        const float normalization = std::tanh(drive);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < samples; ++i)
                buffer.setSample(ch, i, std::tanh((buffer.getSample(ch, i) + bias) * drive) / normalization * output);
    }
    else if (name.containsIgnoreCase("Reverb"))
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = value("room", 0.45f);
        rp.damping = value("damping", 0.4f);
        rp.width = value("width", 1.0f);
        rp.wetLevel = value("wet", 0.25f);
        rp.dryLevel = 1.0f;
        reverb.setParameters(rp);
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        reverb.process(context);
    }
    else if (name.containsIgnoreCase("Delay"))
    {
        const float delayMs = value("time", 320.0f);
        const float feedback = value("feedback", 0.28f);
        const bool pingPong = value("pingPong", 0.0f) >= 0.5f;
        delay.setDelay(juce::jlimit(1.0f, (float)(currentRate * 1.4),
                                   delayMs * (float)currentRate / 1000.0f));
        for (int i = 0; i < samples; ++i)
        {
            const float inputL = buffer.getSample(0, i);
            const float inputR = channels > 1 ? buffer.getSample(1, i) : inputL;
            const float delayedL = delay.popSample(0);
            const float delayedR = channels > 1 ? delay.popSample(1) : delayedL;
            delay.pushSample(0, inputL + (pingPong ? delayedR : delayedL) * feedback);
            if (channels > 1) delay.pushSample(1, inputR + (pingPong ? delayedL : delayedR) * feedback);
            buffer.setSample(0, i, inputL + delayedL);
            if (channels > 1) buffer.setSample(1, i, inputR + delayedR);
        }
    }

    for (int ch = 0; ch < channels; ++ch)
        for (int i = 0; i < samples; ++i)
        {
            const float wet = buffer.getSample(ch, i);
            buffer.setSample(ch, i, dryBuffer.getSample(ch, i) * (1.0f - mix) + wet * mix);
        }
}

double ECNativeVocalProcessor::getTailLengthSeconds() const
{
    return getName().containsIgnoreCase("Reverb") ? 4.0
         : getName().containsIgnoreCase("Delay") ? 2.5 : 0.0;
}

juce::AudioProcessorEditor* ECNativeVocalProcessor::createEditor() { return new ECNativeEditor(*this); }

void ECNativeVocalProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void ECNativeVocalProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
    {
        const auto incoming = juce::ValueTree::fromXml(*xml);
        auto merged = parameters.copyState();
        // Merge only parameter values that exist in the incoming preset. Newer
        // controls keep their defaults when loading older EC Audio plug-in states.
        for (int i = 0; i < incoming.getNumChildren(); ++i)
        {
            const auto sourceParameter = incoming.getChild(i);
            const auto parameterId = sourceParameter.getProperty("id");
            for (int j = 0; j < merged.getNumChildren(); ++j)
            {
                auto destinationParameter = merged.getChild(j);
                if (destinationParameter.getProperty("id") == parameterId)
                {
                    destinationParameter.setProperty("value", sourceParameter.getProperty("value"), nullptr);
                    break;
                }
            }
        }
        parameters.replaceState(merged);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ECNativeVocalProcessor(); }
