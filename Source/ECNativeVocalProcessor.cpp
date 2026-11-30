#include "ECNativeVocalProcessor.h"

namespace {
class ECNativeEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ECNativeEditor(ECNativeVocalProcessor& p) : AudioProcessorEditor(p), processor(p)
    {
        setSize(390,270);
        title.setText(processor.getName(),juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));
        title.setColour(juce::Label::textColourId,juce::Colour(0xffeaf5ff));
        addAndMakeVisible(title);
        const juce::String names[]{"Amount","Tone","Mix"};
        const juce::String ids[]{"amount","tone","mix"};
        for(int i=0;i<3;++i){
            labels[(size_t)i].setText(names[i],juce::dontSendNotification);
            labels[(size_t)i].setColour(juce::Label::textColourId,juce::Colour(0xff9aabc0));
            addAndMakeVisible(labels[(size_t)i]);
            sliders[(size_t)i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            sliders[(size_t)i].setTextBoxStyle(juce::Slider::TextBoxBelow,false,68,20);
            sliders[(size_t)i].setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff28c7df));
            addAndMakeVisible(sliders[(size_t)i]);
            attachments[(size_t)i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,ids[i],sliders[(size_t)i]);
        }
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0b111b));
        g.setColour(juce::Colour(0xff182536));g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(8),9);
        g.setColour(juce::Colour(0xff28c7df));g.fillRoundedRectangle(18,16,4,42,2);
        g.setColour(juce::Colour(0xff26394e));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8),9,1);
    }
    void resized() override {
        title.setBounds(34,20,320,36);
        for(int i=0;i<3;++i){int x=24+i*120;labels[(size_t)i].setBounds(x,75,110,22);sliders[(size_t)i].setBounds(x,98,110,145);}
    }
private:
    ECNativeVocalProcessor& processor;
    juce::Label title;
    std::array<juce::Label,3> labels;
    std::array<juce::Slider,3> sliders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,3> attachments;
};
}

ECNativeVocalProcessor::ECNativeVocalProcessor()
: AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
  parameters(*this,nullptr,"EC_PARAMS",createParameters()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ECNativeVocalProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterFloat>("amount","Amount",0.0f,1.0f,0.5f));
    p.add(std::make_unique<juce::AudioParameterFloat>("tone","Tone",20.0f,20000.0f,12000.0f));
    p.add(std::make_unique<juce::AudioParameterFloat>("mix","Mix",0.0f,1.0f,1.0f));
    return p;
}
void ECNativeVocalProcessor::prepareToPlay(double rate,int block)
{
    currentRate=rate;
    juce::dsp::ProcessSpec spec{rate,(juce::uint32)block,(juce::uint32)getTotalNumOutputChannels()};
    eqFilter.prepare(spec);compressor.prepare(spec);reverb.prepare(spec);delay.prepare(spec);
    delay.setMaximumDelayInSamples((int)(rate*1.5));
    delay.reset();
}
void ECNativeVocalProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels=buffer.getNumChannels(), samples=buffer.getNumSamples();
    const float amount=parameters.getRawParameterValue("amount")->load();
    const float tone=parameters.getRawParameterValue("tone")->load();
    const float mix=parameters.getRawParameterValue("mix")->load();
    juce::AudioBuffer<float> dry;dry.makeCopyOf(buffer);
    const juce::String name=JucePlugin_Name;
    if(name.containsIgnoreCase("Equalizer")){
        eqFilter.state = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentRate,juce::jlimit(20.0f,18000.0f,tone));
        juce::dsp::AudioBlock<float> block(buffer);juce::dsp::ProcessContextReplacing<float> ctx(block);eqFilter.process(ctx);
    }else if(name.containsIgnoreCase("Compressor")||name.containsIgnoreCase("De-Esser")){
        compressor.setThreshold(name.containsIgnoreCase("De-Esser")?-28.0f+amount*12.0f:-36.0f+amount*30.0f);
        compressor.setRatio(name.containsIgnoreCase("De-Esser")?4.0f+amount*8.0f:1.0f+amount*11.0f);
        compressor.setAttack(5.0f);compressor.setRelease(90.0f);
        juce::dsp::AudioBlock<float> block(buffer);juce::dsp::ProcessContextReplacing<float> ctx(block);compressor.process(ctx);
    }else if(name.containsIgnoreCase("Saturator")){
        const float drive=1.0f+amount*12.0f;
        for(int ch=0;ch<channels;++ch)for(int i=0;i<samples;++i)buffer.setSample(ch,i,std::tanh(buffer.getSample(ch,i)*drive)/std::tanh(drive));
    }else if(name.containsIgnoreCase("Reverb")){
        juce::dsp::Reverb::Parameters rp;rp.roomSize=.2f+amount*.75f;rp.damping=.2f;rp.wetLevel=amount*.5f;rp.dryLevel=1.0f-amount*.25f;rp.width=.8f;reverb.setParameters(rp);
        juce::dsp::AudioBlock<float> block(buffer);juce::dsp::ProcessContextReplacing<float> ctx(block);reverb.process(ctx);
    }else if(name.containsIgnoreCase("Delay")){
        const int delaySamples=juce::jlimit(1,(int)(currentRate*1.4),(int)(currentRate*(.08f+amount*.65f)));
        delay.setDelay((float)delaySamples);
        for(int i=0;i<samples;++i)for(int ch=0;ch<channels;++ch){float input=buffer.getSample(ch,i);float delayed=delay.popSample(ch);delay.pushSample(ch,input+delayed*.28f);buffer.setSample(ch,i,input+delayed*.45f);}
    }
    for(int ch=0;ch<channels;++ch)for(int i=0;i<samples;++i){float wet=buffer.getSample(ch,i);buffer.setSample(ch,i,dry.getSample(ch,i)*(1.0f-mix)+wet*mix);}
}
double ECNativeVocalProcessor::getTailLengthSeconds() const {return getName().containsIgnoreCase("Reverb")?4.0:getName().containsIgnoreCase("Delay")?1.5:0.0;}
juce::AudioProcessorEditor* ECNativeVocalProcessor::createEditor(){return new ECNativeEditor(*this);}
void ECNativeVocalProcessor::getStateInformation(juce::MemoryBlock& dest){auto state=parameters.copyState();std::unique_ptr<juce::XmlElement> xml(state.createXml());copyXmlToBinary(*xml,dest);}
void ECNativeVocalProcessor::setStateInformation(const void* data,int size){std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));if(xml&&xml->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ECNativeVocalProcessor();}
