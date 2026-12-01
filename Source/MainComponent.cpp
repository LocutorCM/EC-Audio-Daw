#include "MainComponent.h"

namespace {
const juce::Colour bg{0xff090d14}, panel{0xff111722}, panel2{0xff182231}, line{0xff263447}, muted{0xff8392a8};
const juce::Colour cyan{0xff28c7df}, blue{0xff4e8de8}, purple{0xff9865e8}, pink{0xffd653b4}, green{0xff54b98a}, amber{0xffd59a4c};
const juce::Colour palette[]{cyan,blue,purple,pink,green,amber};
void buttonStyle(juce::TextButton& b, juce::Colour c){b.setColour(juce::TextButton::buttonColourId,c);b.setColour(juce::TextButton::textColourOffId,juce::Colours::white);b.setColour(juce::TextButton::buttonOnColourId,c.brighter(.2f));}
float interpolateAutomation(const std::vector<std::pair<juce::int64,float>>& points, juce::int64 position, float fallback){if(points.empty())return fallback;auto upper=std::lower_bound(points.begin(),points.end(),position,[](const auto& point,juce::int64 sample){return point.first<sample;});if(upper==points.begin())return upper->second;if(upper==points.end())return points.back().second;const auto& b=*upper;const auto& a=*(upper-1);const auto span=juce::jmax((juce::int64)1,b.first-a.first);const float fraction=(float)(position-a.first)/(float)span;return a.second+(b.second-a.second)*fraction;}
}
MainComponent::MainComponent(){
 formats.registerBasicFormats();
 for(auto* b:{&importButton,&addTrackButton,&saveSessionButton,&loadSessionButton,&playButton,&stopButton,&recordButton,&exportButton,&audioSettingsButton,&inputMonitorButton,&punchInButton}) addAndMakeVisible(b);
 buttonStyle(importButton,panel2);buttonStyle(addTrackButton,panel2);buttonStyle(saveSessionButton,panel2);buttonStyle(loadSessionButton,panel2);buttonStyle(playButton,juce::Colour(0xff126f80));buttonStyle(stopButton,panel2);buttonStyle(recordButton,juce::Colour(0xffa83d55));buttonStyle(exportButton,juce::Colour(0xff315c75));buttonStyle(audioSettingsButton,juce::Colour(0xff315c75));buttonStyle(inputMonitorButton,juce::Colour(0xff315c75));buttonStyle(punchInButton,juce::Colour(0xff76522b));
 punchInButton.setClickingTogglesState(true); punchInButton.onClick=[this]{setStatus(punchInButton.getToggleState()?"PUNCH-IN ARMED · START PLAYBACK, THEN RECORD":"PUNCH-IN DISARMED");};
 inputMonitorButton.onClick=[this]{const bool enabled=!inputCaptureCallback.monitorEnabled.load();inputCaptureCallback.monitorEnabled.store(enabled);inputMonitorButton.setButtonText(enabled?"MONITOR ON":"MONITOR OFF");setStatus(enabled?"INPUT MONITORING ENABLED · USE HEADPHONES":"INPUT MONITORING DISABLED");};
 addAndMakeVisible(statusLabel);addAndMakeVisible(tempoLabel);addAndMakeVisible(brandLabel);
 addAndMakeVisible(scanPluginsButton);addAndMakeVisible(pluginCountLabel);
 addAndMakeVisible(auxBusSelector); addAndMakeVisible(auxSendSlider); addAndMakeVisible(auxSendLabel);
 addAndMakeVisible(fadeInSlider); addAndMakeVisible(fadeOutSlider); addAndMakeVisible(fadeInLabel); addAndMakeVisible(fadeOutLabel);
 fadeInSlider.setRange(0.0,10.0,0.05); fadeOutSlider.setRange(0.0,10.0,0.05);
 fadeInSlider.setSliderStyle(juce::Slider::LinearHorizontal); fadeOutSlider.setSliderStyle(juce::Slider::LinearHorizontal);
 fadeInSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,42,18); fadeOutSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,42,18);
 fadeInSlider.onValueChange=[this]{if(juce::isPositiveAndBelow(selectedTrack,(int)tracks.size()))tracks[(size_t)selectedTrack]->fadeInSamples=(juce::int64)(fadeInSlider.getValue()*sampleRate);};
 fadeOutSlider.onValueChange=[this]{if(juce::isPositiveAndBelow(selectedTrack,(int)tracks.size()))tracks[(size_t)selectedTrack]->fadeOutSamples=(juce::int64)(fadeOutSlider.getValue()*sampleRate);};
 fadeInLabel.setText("FADE IN",juce::dontSendNotification); fadeOutLabel.setText("FADE OUT",juce::dontSendNotification);
 fadeInLabel.setColour(juce::Label::textColourId,muted); fadeOutLabel.setColour(juce::Label::textColourId,muted);
 fadeInLabel.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold"))); fadeOutLabel.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
 addAndMakeVisible(masterLimiterButton); addAndMakeVisible(masterCeilingSlider); addAndMakeVisible(masterMeterLabel);
 auxBusSelector.addItem("NO AUX SEND", 1);
 for (int i=0;i<4;++i) auxBusSelector.addItem("AUX RETURN " + juce::String(i+1), i+2);
 auxBusSelector.setSelectedId(1,juce::dontSendNotification);
 auxBusSelector.onChange=[this]{if(juce::isPositiveAndBelow(selectedTrack,(int)tracks.size())) tracks[(size_t)selectedTrack]->auxBus=auxBusSelector.getSelectedId()-1;};
 auxSendSlider.setRange(0.0,1.0,0.01); auxSendSlider.setValue(0.0,juce::dontSendNotification);
 auxSendSlider.setSliderStyle(juce::Slider::LinearHorizontal); auxSendSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,48,18);
 auxSendSlider.onValueChange=[this]{if(juce::isPositiveAndBelow(selectedTrack,(int)tracks.size())) tracks[(size_t)selectedTrack]->auxSend=(float)auxSendSlider.getValue();};
 auxSendLabel.setText("AUX SEND",juce::dontSendNotification); auxSendLabel.setColour(juce::Label::textColourId,muted); auxSendLabel.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
 masterCeilingSlider.setRange(-12.0,0.0,0.1); masterCeilingSlider.setValue(-1.0,juce::dontSendNotification);
 masterCeilingSlider.setSliderStyle(juce::Slider::LinearHorizontal); masterCeilingSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,42,18);
 masterCeilingSlider.onValueChange=[this]{masterCeilingDb.store((float)masterCeilingSlider.getValue(),std::memory_order_relaxed);};
 masterLimiterButton.setClickingTogglesState(true); masterLimiterButton.setToggleState(true,juce::dontSendNotification);
 buttonStyle(masterLimiterButton,juce::Colour(0xff236b61));
 masterLimiterButton.onClick=[this]{const bool enabled=masterLimiterButton.getToggleState();masterLimiterEnabled.store(enabled,std::memory_order_relaxed);masterLimiterButton.setButtonText(enabled?"LIMITER ON":"LIMITER OFF");};
 masterMeterLabel.setText("PEAK -∞ dB",juce::dontSendNotification); masterMeterLabel.setColour(juce::Label::textColourId,muted); masterMeterLabel.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
 setWantsKeyboardFocus(true);
 pluginFormats.addDefaultFormats();
 pluginCountLabel.setText("0 PLUGINS FOUND",juce::dontSendNotification);
 pluginCountLabel.setColour(juce::Label::textColourId,muted);pluginCountLabel.setFont(juce::Font(juce::FontOptions(9.0f)));
 buttonStyle(scanPluginsButton,juce::Colour(0xff315c75));scanPluginsButton.onClick=[this]{scanPlugins();};
 for(int i=0;i<10;++i){
     pluginSlots[(size_t)i]=std::make_unique<juce::ComboBox>();
     addAndMakeVisible(*pluginSlots[(size_t)i]);
     pluginSlots[(size_t)i]->addItem("Empty insert",1);
     pluginSlots[(size_t)i]->setSelectedId(1,juce::dontSendNotification);
     pluginSlots[(size_t)i]->onChange=[this,i]{pluginSlotChanged(i,pluginSlots[(size_t)i]->getSelectedId());};
     pluginBypassButtons[(size_t)i]=std::make_unique<juce::TextButton>("ON");
     addAndMakeVisible(*pluginBypassButtons[(size_t)i]);
     buttonStyle(*pluginBypassButtons[(size_t)i],juce::Colour(0xff236b61));
     pluginBypassButtons[(size_t)i]->setClickingTogglesState(true);
     pluginBypassButtons[(size_t)i]->onClick=[this,i]{
         if (!juce::isPositiveAndBelow(selectedTrack,(int)tracks.size())) return;
         auto& bypassed=tracks[(size_t)selectedTrack]->pluginBypassed[(size_t)i];
         bypassed.store(pluginBypassButtons[(size_t)i]->getToggleState(),std::memory_order_relaxed);
         pluginBypassButtons[(size_t)i]->setButtonText(bypassed.load()?"BYP":"ON");
         setStatus(bypassed.load()?"INSERT "+juce::String(i+1)+" BYPASSED":"INSERT "+juce::String(i+1)+" ACTIVE");
     };
     pluginUpButtons[(size_t)i]=std::make_unique<juce::TextButton>("↑");
     addAndMakeVisible(*pluginUpButtons[(size_t)i]);
     buttonStyle(*pluginUpButtons[(size_t)i],juce::Colour(0xff34465b));
     pluginUpButtons[(size_t)i]->onClick=[this,i]{movePluginSlot(i,-1);};
     pluginDownButtons[(size_t)i]=std::make_unique<juce::TextButton>("↓");
     addAndMakeVisible(*pluginDownButtons[(size_t)i]);
     buttonStyle(*pluginDownButtons[(size_t)i],juce::Colour(0xff34465b));
     pluginDownButtons[(size_t)i]->onClick=[this,i]{movePluginSlot(i,1);};
     pluginEditButtons[(size_t)i]=std::make_unique<juce::TextButton>("EDIT");
     addAndMakeVisible(*pluginEditButtons[(size_t)i]);
     buttonStyle(*pluginEditButtons[(size_t)i],juce::Colour(0xff315c75));
     pluginEditButtons[(size_t)i]->onClick=[this,i]{openPluginEditor(i);};
 }
 brandLabel.setText("EC AUDIO",juce::dontSendNotification);brandLabel.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));brandLabel.setColour(juce::Label::textColourId,juce::Colours::white);
 tempoLabel.setText("124.00 BPM     4/4     48 kHz     24 bit",juce::dontSendNotification);tempoLabel.setColour(juce::Label::textColourId,juce::Colours::white);tempoLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
 statusLabel.setText("READY  ·  Import audio to start your session",juce::dontSendNotification);statusLabel.setColour(juce::Label::textColourId,muted);statusLabel.setFont(juce::Font(juce::FontOptions(10.0f)));
 importButton.onClick=[this]{importFiles();};addTrackButton.onClick=[this]{importFiles();};playButton.onClick=[this]{if(tracks.empty()){setStatus("Import audio first.");return;}for(auto& t:tracks)t->transport.start();isPlaying=true;setStatus("PLAYING  ·  "+juce::String(tracks.size())+" tracks");};
 stopButton.onClick=[this]{stopAll();setStatus("STOPPED");};
 recordButton.onClick=[this]{if(recording)finishRecording();else beginRecording();};
 exportButton.onClick=[this]{exportMix();};
 saveSessionButton.onClick=[this]{saveSession();};
 loadSessionButton.onClick=[this]{loadSession();};
 audioSettingsButton.onClick=[this]{
     if(audioSettingsWindow){audioSettingsWindow->setVisible(true);audioSettingsWindow->toFront(true);return;}
     auto* selector = new juce::AudioDeviceSelectorComponent(deviceManager, 1, 8, 1, 2, false, false, true, false);
     auto window = std::make_unique<juce::DocumentWindow>("EC Audio · Audio Setup", panel, juce::DocumentWindow::closeButton);
     window->setUsingNativeTitleBar(true);window->setResizable(true,true);window->setContentOwned(selector,true);
     window->centreWithSize(560,440);window->setVisible(true);audioSettingsWindow=std::move(window);
 };
 setAudioChannels(2,2);
 deviceManager.addAudioCallback(&inputCaptureCallback);setSize(1600,980);refreshPluginSlotsForSelectedTrack();startTimerHz(24);grabKeyboardFocus();
}
MainComponent::~MainComponent(){activeRecordingWriter.store(nullptr);inputCaptureCallback.writer.store(nullptr);for(auto& writer:inputCaptureCallback.channelWriters)writer.store(nullptr);deviceManager.removeAudioCallback(&inputCaptureCallback);recordingWriter.reset();inputRecordingWriter.reset();for(auto& writer:channelRecordingWriters)writer.reset();recordingThread.stopThread(2000);audioSettingsWindow.reset();stopTimer();shutdownAudio();stopAll();for(auto& t:tracks){t->transport.setSource(nullptr);t->source.reset();}}
void MainComponent::prepareToPlay(int block,double rate){sampleRate=rate;scratch.setSize(2,block);for(auto& aux:auxBuffers)aux.setSize(2,block);juce::dsp::ProcessSpec masterSpec{rate,(juce::uint32)block,2};masterLimiter.prepare(masterSpec);masterLimiter.setRelease(100.0f);masterLimiter.setThreshold(masterCeilingDb.load(std::memory_order_relaxed));for(auto& t:tracks)t->transport.prepareToPlay(block,rate);}
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info){
 info.clearActiveBufferRegion();bool solo=false;for(auto& t:tracks)solo|=t->solo;
 if(scratch.getNumSamples()<info.numSamples)scratch.setSize(2,info.numSamples,false,false);
 for(auto& aux:auxBuffers){if(aux.getNumSamples()<info.numSamples)aux.setSize(2,info.numSamples,false,false);aux.clear(0,info.numSamples);}
 for(auto& t:tracks){
 if(!t->source||t->mute||(solo&&!t->solo))continue;
 const double sourceRate = t->source->getAudioFormatReader()->sampleRate;
 const auto clipLength = juce::jmax((juce::int64)1, (juce::int64)((t->trimEndSamples - t->trimStartSamples) * sampleRate / juce::jmax(1.0, sourceRate)));
 if (playhead < t->timelineStartSamples || playhead >= t->timelineStartSamples + clipLength) {
     if (t->timelineStarted) { t->transport.stop(); t->timelineStarted = false; }
     continue;
 }
 if (!t->timelineStarted) {
     t->transport.setPosition((double)t->trimStartSamples / juce::jmax(1.0, sourceRate));
     t->transport.start();
     t->timelineStarted = true;
 }
 scratch.clear();
 const int trackSamples = (int)juce::jmin((juce::int64)info.numSamples, t->timelineStartSamples + clipLength - playhead);
 t->transport.getNextAudioBlock({&scratch,0,trackSamples});
 { const juce::ScopedLock lock(pluginLock); juce::MidiBuffer midi; for(size_t slot=0;slot<t->plugins.size();++slot) if(t->plugins[slot] && !t->pluginBypassed[slot].load(std::memory_order_relaxed)) t->plugins[slot]->processBlock(scratch,midi); }
 for(int i=0;i<trackSamples;++i){const auto position=playhead+i;const auto clipOffset=position-t->timelineStartSamples;const float gain=t->gain*interpolateAutomation(t->gainAutomation,position,1.0f);const float pan=juce::jlimit(-1.0f,1.0f,interpolateAutomation(t->panAutomation,position,t->pan));float envelope=1.0f;if(t->fadeInSamples>0)envelope=juce::jmin(envelope,juce::jlimit(0.0f,1.0f,(float)clipOffset/(float)t->fadeInSamples));if(t->fadeOutSamples>0)envelope=juce::jmin(envelope,juce::jlimit(0.0f,1.0f,(float)(clipLength-clipOffset)/(float)t->fadeOutSamples));const float leftGain=gain*envelope*(pan>0?1.0f-pan:1.0f),rightGain=gain*envelope*(pan<0?1.0f+pan:1.0f);scratch.setSample(0,i,scratch.getSample(0,i)*leftGain);if(scratch.getNumChannels()>1)scratch.setSample(1,i,scratch.getSample(1,i)*rightGain);}
 float trackPeak=0.0f;for(int ch=0;ch<juce::jmin(2,scratch.getNumChannels());++ch)trackPeak=juce::jmax(trackPeak,scratch.getMagnitude(ch,0,trackSamples));t->meterPeak.store(juce::Decibels::gainToDecibels(trackPeak,-100.0f),std::memory_order_relaxed);
 if(t->auxBus>0 && t->auxBus<=4 && t->auxSend>0.0f){auto& aux=auxBuffers[(size_t)(t->auxBus-1)];aux.addFrom(0,0,scratch,0,0,trackSamples,t->auxSend);if(aux.getNumChannels()>1 && scratch.getNumChannels()>1)aux.addFrom(1,0,scratch,1,0,trackSamples,t->auxSend);}
 if(info.buffer->getNumChannels()>0)info.buffer->addFrom(0,info.startSample,scratch,0,0,trackSamples);
 if(info.buffer->getNumChannels()>1)info.buffer->addFrom(1,info.startSample,scratch,1,0,trackSamples);}
 for(size_t bus=0;bus<auxBuffers.size();++bus){if(info.buffer->getNumChannels()>0)info.buffer->addFrom(0,info.startSample,auxBuffers[bus],0,0,info.numSamples,auxReturnGain[bus]);if(info.buffer->getNumChannels()>1)info.buffer->addFrom(1,info.startSample,auxBuffers[bus],1,0,info.numSamples,auxReturnGain[bus]);}
 info.buffer->applyGain(info.startSample,info.numSamples,.85f);
 if(masterLimiterEnabled.load(std::memory_order_relaxed)){masterLimiter.setThreshold(masterCeilingDb.load(std::memory_order_relaxed));juce::dsp::AudioBlock<float> masterBlock(*info.buffer);auto activeBlock=masterBlock.getSubBlock((size_t)info.startSample,(size_t)info.numSamples);juce::dsp::ProcessContextReplacing<float> masterContext(activeBlock);masterLimiter.process(masterContext);}
 float masterPeak=0.0f;for(int ch=0;ch<juce::jmin(2,info.buffer->getNumChannels());++ch)masterPeak=juce::jmax(masterPeak,info.buffer->getMagnitude(ch,info.startSample,info.numSamples));masterPeakDb.store(juce::Decibels::gainToDecibels(masterPeak,-100.0f),std::memory_order_relaxed);
 if (auto* writer = activeRecordingWriter.load(std::memory_order_relaxed))
 {
     const float* recordedChannels[2] {
         info.buffer->getReadPointer(0, info.startSample),
         info.buffer->getReadPointer(1, info.startSample)
     };
     writer->write(recordedChannels, info.numSamples);
 }
 if(isPlaying)playhead+=info.numSamples;
}
void MainComponent::releaseResources(){for(auto& t:tracks)t->transport.releaseResources();}
void MainComponent::setStatus(const juce::String& s){statusLabel.setText(s,juce::dontSendNotification);}
void MainComponent::importFiles(){
 auto chooser=std::make_shared<juce::FileChooser>("Import audio",juce::File(),"*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
 chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::canSelectMultipleItems,[this,chooser](const juce::FileChooser& fc){for(auto& f:fc.getResults())addFile(f);});
}
void MainComponent::addFile(const juce::File& f){
 std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(f));if(!reader){setStatus("Unsupported audio file: "+f.getFileName());return;}
 auto t=std::make_unique<Track>();t->file=f;t->name=f.getFileNameWithoutExtension();t->colour=palette[tracks.size()%6];
 const auto rate=reader->sampleRate;const auto length=reader->lengthInSamples;const int bins=700;t->peaks.resize(bins);
 juce::AudioBuffer<float> one((int)reader->numChannels,1);
 for(int i=0;i<bins;++i){auto a=(juce::int64)((double)length*i/bins),z=(juce::int64)((double)length*(i+1)/bins);float peak=0;
  for(auto s=a;s<z;s+=juce::jmax((juce::int64)1,(z-a)/48)){if(reader->read(&one,0,1,s,true,false))for(int ch=0;ch<one.getNumChannels();++ch)peak=juce::jmax(peak,std::abs(one.getSample(ch,0)));}
  t->peaks[(size_t)i]=peak;}
 t->trimEndSamples = length;
 t->source=std::make_unique<juce::AudioFormatReaderSource>(reader.release(),true);t->transport.setSource(t->source.get(),0,nullptr,rate);t->transport.prepareToPlay(512,sampleRate);
 tracks.push_back(std::move(t));selectedTrack=(int)tracks.size()-1;refreshPluginSlotsForSelectedTrack();setStatus("IMPORTED  ·  "+f.getFileName());repaint();
}
void MainComponent::stopAll(){for(auto& t:tracks){t->transport.stop();t->transport.setPosition(0);t->timelineStarted=false;}isPlaying=false;playhead=0;repaint();}
void MainComponent::beginRecording()
{
    auto chooser = std::make_shared<juce::FileChooser>("Record stereo master + microphone input",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("EC Audio Recording.wav"), "*.wav");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::warnAboutOverwriting,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File()) return;
            if (file.getFileExtension().isEmpty()) file = file.withFileExtension(".wav");
            auto stream = file.createOutputStream();
            if (!stream) { setStatus("RECORD ERROR · Cannot create master WAV"); return; }
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> writer(
                wav.createWriterFor(stream.release(), sampleRate, 2, 24, {}, 0));
            if (!writer) { setStatus("RECORD ERROR · WAV writer unavailable"); return; }

            recordingThread.startThread();
            recordingWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
                writer.release(), recordingThread, 32768);
            activeVocalRecordingFile = file.getSiblingFile(file.getFileNameWithoutExtension() + " - VOCAL.wav");
            auto vocalStream = activeVocalRecordingFile.createOutputStream();
            if (vocalStream)
            {
                std::unique_ptr<juce::AudioFormatWriter> vocalWriter(
                    wav.createWriterFor(vocalStream.release(), sampleRate, 2, 24, {}, 0));
                if (vocalWriter)
                {
                    inputRecordingWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
                        vocalWriter.release(), recordingThread, 32768);
                    inputCaptureCallback.writer.store(inputRecordingWriter.get(), std::memory_order_release);
                }
            }
            for (int channel = 0; channel < 8; ++channel)
            {
                channelRecordingFiles[(size_t)channel] = file.getSiblingFile(
                    file.getFileNameWithoutExtension() + " - INPUT " + juce::String(channel + 1) + ".wav");
                auto channelStream = channelRecordingFiles[(size_t)channel].createOutputStream();
                if (channelStream)
                {
                    std::unique_ptr<juce::AudioFormatWriter> monoWriter(
                        wav.createWriterFor(channelStream.release(), sampleRate, 1, 24, {}, 0));
                    if (monoWriter)
                    {
                        channelRecordingWriters[(size_t)channel] =
                            std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
                                monoWriter.release(), recordingThread, 16384);
                        inputCaptureCallback.channelWriters[(size_t)channel].store(
                            channelRecordingWriters[(size_t)channel].get(), std::memory_order_release);
                    }
                }
            }
            activeRecordingWriter.store(recordingWriter.get(), std::memory_order_release);
            recordingPunchIn = punchInButton.getToggleState() && isPlaying;
            punchInStartSamples = playhead;
            recording = true;
            recordButton.setButtonText("■ REC");
            setStatus(recordingPunchIn ? "PUNCH-IN RECORDING · INPUT TAKE ALIGNED TO PLAYHEAD" : "RECORDING · MASTER MIX + DRY INPUT TAKE");
        });
}
void MainComponent::finishRecording()
{
    activeRecordingWriter.store(nullptr, std::memory_order_release);
    inputCaptureCallback.writer.store(nullptr, std::memory_order_release);
    for (auto& writer : inputCaptureCallback.channelWriters) writer.store(nullptr, std::memory_order_release);
    recording = false;
    recordingWriter.reset();
    inputRecordingWriter.reset();
    for (auto& writer : channelRecordingWriters) writer.reset();
    recordButton.setButtonText("●");
    if (activeVocalRecordingFile.existsAsFile() && activeVocalRecordingFile.getSize() > 44)
    {
        addFile(activeVocalRecordingFile);
        if (recordingPunchIn && !tracks.empty()) tracks.back()->timelineStartSamples = punchInStartSamples;
        for (int channel = 0; channel < 8; ++channel)
        {
            const auto& channelFile = channelRecordingFiles[(size_t)channel];
            if (channelFile.existsAsFile() && channelFile.getSize() > 44)
            {
                addFile(channelFile);
                if (recordingPunchIn && !tracks.empty()) tracks.back()->timelineStartSamples = punchInStartSamples;
            }
        }
        setStatus("INPUT TAKES ADDED AS SEPARATE TRACKS");
    }
    else
        setStatus("MASTER MIX SAVED · NO INPUT SIGNAL RECORDED");
    recordingPunchIn = false;
}
void MainComponent::exportMix(){
 if(tracks.empty()){setStatus("Nothing to export.");return;}
 auto chooser=std::make_shared<juce::FileChooser>("Export stereo WAV",juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("EC Audio Daw Mix.wav"),"*.wav");
 chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[this,chooser](const juce::FileChooser& fc){
  auto file=fc.getResult();if(file==juce::File())return;if(file.getFileExtension().isEmpty())file=file.withFileExtension(".wav");
  const double outRate=sampleRate;constexpr int block=512;juce::WavAudioFormat wav;auto stream=file.createOutputStream();if(!stream){setStatus("Cannot create export file.");return;}
  std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),outRate,2,24,{},0));if(!writer){setStatus("Cannot create WAV writer.");return;}
  std::vector<std::unique_ptr<juce::AudioFormatReaderSource>> src;std::vector<std::unique_ptr<juce::AudioTransportSource>> players;std::vector<int> trackIndices;juce::int64 longest=0;
  for(auto& t:tracks){std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(t->file));if(!rd)continue;const auto clipProjectLength=(juce::int64)((t->trimEndSamples-t->trimStartSamples)*outRate/rd->sampleRate);longest=juce::jmax(longest,t->timelineStartSamples+clipProjectLength);auto s=std::make_unique<juce::AudioFormatReaderSource>(rd.release(),true);auto p=std::make_unique<juce::AudioTransportSource>();auto rate=s->getAudioFormatReader()->sampleRate;p->setSource(s.get(),0,nullptr,rate);p->prepareToPlay(block,outRate);src.push_back(std::move(s));players.push_back(std::move(p));trackIndices.push_back((int)(&t-&tracks[0]));}
  juce::AudioBuffer<float> mix(2,block),tmp(2,block);std::array<juce::AudioBuffer<float>,4> exportAux;for(auto& aux:exportAux)aux.setSize(2,block);juce::dsp::Limiter<float> exportLimiter;juce::dsp::ProcessSpec exportSpec{outRate,(juce::uint32)block,2};exportLimiter.prepare(exportSpec);exportLimiter.setRelease(100.0f);exportLimiter.setThreshold(masterCeilingDb.load(std::memory_order_relaxed));bool anySolo=false;for(auto& t:tracks)anySolo|=t->solo;
  for(juce::int64 pos=0;pos<longest;pos+=block){int n=(int)juce::jmin((juce::int64)block,longest-pos);mix.clear();for(auto& aux:exportAux)aux.clear(0,n);for(size_t i=0;i<players.size();++i){auto& t=*tracks[(size_t)trackIndices[i]];if(t.mute||(anySolo&&!t.solo))continue;const double sourceRate=src[i]->getAudioFormatReader()->sampleRate;const juce::int64 clipProjectLength=(juce::int64)((t.trimEndSamples-t.trimStartSamples)*outRate/juce::jmax(1.0,sourceRate));if(pos<t.timelineStartSamples||pos>=t.timelineStartSamples+clipProjectLength)continue;const int destinationOffset=(int)juce::jmax((juce::int64)0,t.timelineStartSamples-pos);const int clipSamples=(int)juce::jmin((juce::int64)(n-destinationOffset),t.timelineStartSamples+clipProjectLength-pos);if(clipSamples<=0)continue;players[i]->setPosition((double)t.trimStartSamples/sourceRate+(double)(pos+destinationOffset-t.timelineStartSamples)/outRate);tmp.clear();players[i]->getNextAudioBlock({&tmp,0,clipSamples});{const juce::ScopedLock lock(pluginLock);juce::MidiBuffer midi;for(size_t slot=0;slot<t.plugins.size();++slot)if(t.plugins[slot]&&!t.pluginBypassed[slot].load(std::memory_order_relaxed))t.plugins[slot]->processBlock(tmp,midi);}for(int i=0;i<clipSamples;++i){const auto position=pos+destinationOffset+i;const auto clipOffset=position-t.timelineStartSamples;const float gain=t.gain*interpolateAutomation(t.gainAutomation,position,1.0f);const float pan=juce::jlimit(-1.0f,1.0f,interpolateAutomation(t.panAutomation,position,t.pan));float envelope=1.0f;if(t.fadeInSamples>0)envelope=juce::jmin(envelope,juce::jlimit(0.0f,1.0f,(float)clipOffset/(float)t.fadeInSamples));if(t.fadeOutSamples>0)envelope=juce::jmin(envelope,juce::jlimit(0.0f,1.0f,(float)(clipProjectLength-clipOffset)/(float)t.fadeOutSamples));tmp.setSample(0,i,tmp.getSample(0,i)*gain*envelope*(pan>0?1.0f-pan:1.0f));tmp.setSample(1,i,tmp.getSample(1,i)*gain*envelope*(pan<0?1.0f+pan:1.0f));}mix.addFrom(0,destinationOffset,tmp,0,0,clipSamples);mix.addFrom(1,destinationOffset,tmp,1,0,clipSamples);if(t.auxBus>0&&t.auxBus<=4&&t.auxSend>0.0f){auto& aux=exportAux[(size_t)(t.auxBus-1)];aux.addFrom(0,destinationOffset,tmp,0,0,clipSamples,t.auxSend);aux.addFrom(1,destinationOffset,tmp,1,0,clipSamples,t.auxSend);}}for(size_t bus=0;bus<exportAux.size();++bus){mix.addFrom(0,0,exportAux[bus],0,0,n,auxReturnGain[bus]);mix.addFrom(1,0,exportAux[bus],1,0,n,auxReturnGain[bus]);}mix.applyGain(0,n,.85f);if(masterLimiterEnabled.load(std::memory_order_relaxed)){juce::dsp::AudioBlock<float> blockView(mix);auto active=blockView.getSubBlock(0,(size_t)n);juce::dsp::ProcessContextReplacing<float> context(active);exportLimiter.process(context);}writer->writeFromAudioSampleBuffer(mix,0,n);}
  writer.reset();setStatus("EXPORTED  ·  "+file.getFileName());
 });
}

void MainComponent::saveSession()
{
    auto chooser = std::make_shared<juce::FileChooser>("Save EC Audio session",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("EC Audio Session.eca"),
        "*.eca");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::warnAboutOverwriting, [this, chooser](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File()) return;
        if (file.getFileExtension().isEmpty()) file = file.withFileExtension(".eca");
        const auto mediaFolder = file.getParentDirectory().getChildFile(file.getFileNameWithoutExtension() + "_Media");
        if (!mediaFolder.createDirectory())
        {
            setStatus("SESSION MEDIA FOLDER COULD NOT BE CREATED");
            return;
        }
        juce::var root(new juce::DynamicObject());
        auto* rootObject = root.getDynamicObject();
        rootObject->setProperty("format", "EC_AUDIO_SESSION_1");
        rootObject->setProperty("sampleRate", sampleRate);
        juce::Array<juce::var> savedTracks;
        int mediaIndex = 0;
        for (auto& track : tracks)
        {
            ++mediaIndex;
            const auto mediaName = juce::String(mediaIndex).paddedLeft('0', 2) + "_" + track->file.getFileName();
            const auto mediaCopy = mediaFolder.getChildFile(mediaName);
            const bool mediaChanged = !mediaCopy.existsAsFile()
                || mediaCopy.getSize() != track->file.getSize()
                || mediaCopy.getLastModificationTime() != track->file.getLastModificationTime();
            if (mediaChanged)
            {
                if (mediaCopy.existsAsFile()) mediaCopy.deleteFile();
                if (!track->file.copyFileTo(mediaCopy))
                {
                    setStatus("SESSION MEDIA COPY FAILED · " + track->file.getFileName());
                    return;
                }
            }
            juce::var item(new juce::DynamicObject());
            auto* object = item.getDynamicObject();
            object->setProperty("file", track->file.getFullPathName());
            object->setProperty("mediaPath", mediaFolder.getFileName() + "/" + mediaName);
            object->setProperty("gain", track->gain);
            object->setProperty("pan", track->pan);
            object->setProperty("mute", track->mute);
            object->setProperty("solo", track->solo);
            object->setProperty("auxBus", track->auxBus);
            object->setProperty("auxSend", track->auxSend);
            object->setProperty("fadeInSamples", (juce::int64)track->fadeInSamples);
            object->setProperty("fadeOutSamples", (juce::int64)track->fadeOutSamples);
            juce::Array<juce::var> panAutomation;
            for (const auto& point : track->panAutomation) { juce::var p(new juce::DynamicObject()); p.getDynamicObject()->setProperty("sample",(juce::int64)point.first); p.getDynamicObject()->setProperty("value",point.second); panAutomation.add(p); }
            object->setProperty("panAutomation",juce::var(panAutomation));
            object->setProperty("timelineStart", (juce::int64)track->timelineStartSamples);
            object->setProperty("trimStart", (juce::int64)track->trimStartSamples);
            object->setProperty("trimEnd", (juce::int64)track->trimEndSamples);
            juce::Array<juce::var> automation;
            for (const auto& point : track->gainAutomation)
            {
                juce::var p(new juce::DynamicObject());
                p.getDynamicObject()->setProperty("sample", (juce::int64)point.first);
                p.getDynamicObject()->setProperty("value", point.second);
                automation.add(p);
            }
            object->setProperty("automation", juce::var(automation));
            juce::Array<juce::var> inserts;
            for (size_t slot = 0; slot < track->plugins.size(); ++slot)
            {
                auto& plugin = track->plugins[slot];
                juce::var insert(new juce::DynamicObject());
                auto* insertObject = insert.getDynamicObject();
                juce::String encoded;
                if (plugin)
                {
                    juce::MemoryBlock state;
                    plugin->getStateInformation(state);
                    encoded = state.toBase64Encoding();
                    insertObject->setProperty("name", plugin->getName());
                }
                insertObject->setProperty("state", encoded);
                insertObject->setProperty("bypassed", track->pluginBypassed[slot].load(std::memory_order_relaxed));
                inserts.add(insert);
            }
            object->setProperty("inserts", juce::var(inserts));
            savedTracks.add(item);
        }
        rootObject->setProperty("tracks", juce::var(savedTracks));
        if (file.replaceWithText(juce::JSON::toString(root, true)))
            setStatus("SESSION SAVED · " + file.getFileName());
        else
            setStatus("SESSION SAVE FAILED");
    });
}

void MainComponent::loadSession()
{
    auto chooser = std::make_shared<juce::FileChooser>("Open EC Audio session",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.eca");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File()) return;
        auto root = juce::JSON::parse(file);
        auto* rootObject = root.getDynamicObject();
        if (rootObject == nullptr || rootObject->getProperty("format").toString() != "EC_AUDIO_SESSION_1")
        {
            setStatus("INVALID EC AUDIO SESSION");
            return;
        }
        scanPlugins();
        stopAll();
        tracks.clear();
        auto savedTracks = rootObject->getProperty("tracks");
        if (auto* array = savedTracks.getArray())
        {
            for (const auto& item : *array)
            {
                auto* object = item.getDynamicObject();
                if (object == nullptr) continue;
                const auto relativeMedia = object->getProperty("mediaPath").toString();
                juce::File audioFile = relativeMedia.isNotEmpty()
                    ? file.getParentDirectory().getChildFile(relativeMedia)
                    : juce::File(object->getProperty("file").toString());
                if (!audioFile.existsAsFile())
                    audioFile = juce::File(object->getProperty("file").toString());
                if (!audioFile.existsAsFile()) continue;
                addFile(audioFile);
                auto& track = *tracks.back();
                track.gain = (float)object->getProperty("gain");
                track.pan = (float)object->getProperty("pan");
                track.mute = (bool)object->getProperty("mute");
                track.solo = (bool)object->getProperty("solo");
                track.auxBus = juce::jlimit(0,4,(int)object->getProperty("auxBus"));
                track.auxSend = juce::jlimit(0.0f,1.0f,(float)object->getProperty("auxSend"));
                track.fadeInSamples = juce::jmax((juce::int64)0,(juce::int64)object->getProperty("fadeInSamples"));
                track.fadeOutSamples = juce::jmax((juce::int64)0,(juce::int64)object->getProperty("fadeOutSamples"));
                auto panPoints = object->getProperty("panAutomation"); if(auto* points=panPoints.getArray())for(const auto& point:*points)if(auto* p=point.getDynamicObject())track.panAutomation.emplace_back((juce::int64)p->getProperty("sample"),juce::jlimit(-1.0f,1.0f,(float)p->getProperty("value")));
                track.timelineStartSamples = juce::jmax((juce::int64)0, (juce::int64)object->getProperty("timelineStart"));
                track.trimStartSamples = juce::jmax((juce::int64)0, (juce::int64)object->getProperty("trimStart"));
                track.trimEndSamples = juce::jlimit(track.trimStartSamples + 1, track.trimEndSamples, (juce::int64)object->getProperty("trimEnd"));
                auto automation = object->getProperty("automation");
                if (auto* points = automation.getArray())
                    for (const auto& point : *points)
                        if (auto* p = point.getDynamicObject())
                            track.gainAutomation.emplace_back((juce::int64)p->getProperty("sample"),
                                                              (float)p->getProperty("value"));
                auto inserts = object->getProperty("inserts");
                if (auto* insertArray = inserts.getArray())
                {
                    for (int slot = 0; slot < juce::jmin(10, insertArray->size()); ++slot)
                    {
                        auto* insert = insertArray->getReference(slot).getDynamicObject();
                        if (insert == nullptr) continue;
                        const auto pluginName = insert->getProperty("name").toString();
                        if (pluginName.isEmpty()) continue;
                        int descriptionIndex = -1;
                        for (int i = 0; i < pluginDescriptions.size(); ++i)
                            if (pluginDescriptions.getReference(i).name == pluginName) { descriptionIndex = i; break; }
                        if (descriptionIndex < 0) continue;
                        juce::String error;
                        auto instance = pluginFormats.createPluginInstance(pluginDescriptions.getReference(descriptionIndex),
                                                                           sampleRate, 512, error);
                        if (!instance) continue;
                        instance->enableAllBuses();
                        instance->prepareToPlay(sampleRate, 512);
                        juce::MemoryBlock state;
                        state.fromBase64Encoding(insert->getProperty("state").toString());
                        if (state.getSize() > 0) instance->setStateInformation(state.getData(), (int)state.getSize());
                        track.plugins[(size_t)slot] = std::move(instance);
                        track.pluginBypassed[(size_t)slot].store((bool)insert->getProperty("bypassed"),std::memory_order_relaxed);
                        track.pluginSelection[(size_t)slot] = descriptionIndex + 2;
                    }
                }
            }
        }
        selectedTrack = juce::jlimit(0, juce::jmax(0, (int)tracks.size()-1), selectedTrack);
        refreshPluginSlotsForSelectedTrack();
        setStatus("SESSION LOADED · " + file.getFileName());
        repaint();
    });
}
void MainComponent::timerCallback(){if(isPlaying)repaint(timelineArea);masterMeterLabel.setText("PEAK "+juce::String(masterPeakDb.load(std::memory_order_relaxed),1)+" dB",juce::dontSendNotification);}

void MainComponent::refreshTrackAuxControls(){if(!juce::isPositiveAndBelow(selectedTrack,(int)tracks.size())){auxBusSelector.setSelectedId(1,juce::dontSendNotification);auxSendSlider.setValue(0.0,juce::dontSendNotification);fadeInSlider.setValue(0.0,juce::dontSendNotification);fadeOutSlider.setValue(0.0,juce::dontSendNotification);return;}const auto& t=*tracks[(size_t)selectedTrack];auxBusSelector.setSelectedId(t.auxBus+1,juce::dontSendNotification);auxSendSlider.setValue(t.auxSend,juce::dontSendNotification);fadeInSlider.setValue((double)t.fadeInSamples/juce::jmax(1.0,sampleRate),juce::dontSendNotification);fadeOutSlider.setValue((double)t.fadeOutSamples/juce::jmax(1.0,sampleRate),juce::dontSendNotification);}

void MainComponent::scanPlugins()
{
    setStatus("SCANNING AUDIO UNIT AND VST3 PLUGINS...");
    knownPlugins.clear();
    juce::StringArray paths {
        "/Library/Audio/Plug-Ins/Components",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins/Components").getFullPathName(),
        "/Library/Audio/Plug-Ins/VST3",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins/VST3").getFullPathName()
    };
    for (auto* format : pluginFormats.getFormats())
    {
        juce::FileSearchPath searchPath;
        for (const auto& path : paths)
            if (juce::File(path).isDirectory()) searchPath.add(juce::File(path));
        juce::PluginDirectoryScanner scanner(knownPlugins, *format, searchPath, true, juce::File());
        juce::String error;
        bool failed = false;
        while (scanner.scanNextFile(failed, error)) {}
    }
    pluginDescriptions = knownPlugins.getTypes();
    for (int slot = 0; slot < 10; ++slot)
    {
        auto& combo = *pluginSlots[(size_t) slot];
        combo.clear(juce::dontSendNotification);
        combo.addItem("Empty insert", 1);
        for (int i = 0; i < pluginDescriptions.size(); ++i)
            combo.addItem(pluginDescriptions.getReference(i).name, i + 2);
        combo.setSelectedId(1, juce::dontSendNotification);
    }
    pluginCountLabel.setText(juce::String(pluginDescriptions.size()) + " PLUGINS FOUND", juce::dontSendNotification);
    refreshPluginSlotsForSelectedTrack();
    refreshTrackAuxControls();
    setStatus("PLUGIN SCAN COMPLETE · " + juce::String(pluginDescriptions.size()) + " AU / VST3 plugins");
}

void MainComponent::pluginSlotChanged(int slot, int itemId)
{
    if (!juce::isPositiveAndBelow(slot, 10)) return;
    if (!juce::isPositiveAndBelow(selectedTrack, (int)tracks.size()))
    {
        setStatus("IMPORT OR SELECT A TRACK BEFORE ADDING INSERTS");
        return;
    }
    const juce::ScopedLock lock(pluginLock);
    auto& track = *tracks[(size_t)selectedTrack];
    track.pluginWindows[(size_t)slot].reset();
    if (itemId <= 1)
    {
        track.plugins[(size_t)slot].reset();
        track.pluginBypassed[(size_t)slot].store(false,std::memory_order_relaxed);
        track.pluginSelection[(size_t)slot] = 1;
        setStatus("TRACK INSERT " + juce::String(slot + 1) + " CLEARED");
        refreshPluginSlotsForSelectedTrack();
        return;
    }
    const int index = itemId - 2;
    if (!juce::isPositiveAndBelow(index, pluginDescriptions.size())) return;
    juce::String error;
    auto instance = pluginFormats.createPluginInstance(pluginDescriptions.getReference(index), sampleRate, 512, error);
    if (!instance)
    {
        setStatus("PLUGIN LOAD FAILED · " + error);
        return;
    }
    instance->enableAllBuses();
    instance->prepareToPlay(sampleRate, 512);
    track.plugins[(size_t)slot] = std::move(instance);
    track.pluginBypassed[(size_t)slot].store(false,std::memory_order_relaxed);
    track.pluginSelection[(size_t)slot] = itemId;
    setStatus("TRACK INSERT LOADED · " + pluginDescriptions.getReference(index).name);
    refreshPluginSlotsForSelectedTrack();
}
void MainComponent::drawTrack(juce::Graphics& g,juce::Rectangle<int> a,int i){
 auto& t=*tracks[(size_t)i];g.setColour(i%2?juce::Colour(0xff121a25):juce::Colour(0xff151d29));g.fillRect(a);g.setColour(line);g.drawHorizontalLine(a.getBottom(),(float)a.getX(),(float)a.getRight());
 auto head=a.removeFromLeft(148);g.setColour(t.colour);g.fillRect(head.getX(),head.getY(),3,head.getHeight());g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));g.drawText(t.name.substring(0,18),head.reduced(9,5).removeFromTop(22),juce::Justification::centredLeft);
 g.setFont(9);g.setColour(t.mute?amber:muted);g.drawText(t.mute?"MUTE":"M", juce::Rectangle<int>(head.getX()+10, head.getBottom()-20, 30, 14), juce::Justification::centredLeft);g.setColour(t.solo?cyan:muted);g.drawText(t.solo?"SOLO":"S", juce::Rectangle<int>(head.getX()+49, head.getBottom()-20, 35, 14), juce::Justification::centredLeft);
 auto clip=a.reduced(5,8);
  const double samplesPerPixel = (sampleRate * 16.0) / juce::jmax(1, clip.getWidth());
  const double sourceRate = t.source ? t.source->getAudioFormatReader()->sampleRate : sampleRate;
  const double clipDurationProjectSamples = (t.trimEndSamples - t.trimStartSamples) * sampleRate / juce::jmax(1.0, sourceRate);
  const int clipStartX = clip.getX() + (int)(t.timelineStartSamples / samplesPerPixel);
  const int clipEndX = clipStartX + (int)(clipDurationProjectSamples / samplesPerPixel);
  clip = juce::Rectangle<int>(clipStartX, clip.getY(), juce::jmax(12, clipEndX - clipStartX), clip.getHeight()).getIntersection(a);
  g.setColour(t.colour.withAlpha(.13f));g.fillRoundedRectangle(clip.toFloat(),3);g.setColour(t.colour.withAlpha(.9f));
 if(!t.peaks.empty()){int mid=clip.getCentreY();float scale=clip.getHeight()*.44f;for(int x=clip.getX()+2;x<clip.getRight()-2;++x){auto k=(size_t)juce::jlimit(0,(int)t.peaks.size()-1,(int)((double)(x-clip.getX())/juce::jmax(1,clip.getWidth())*t.peaks.size()));float h=juce::jmax(1.0f,t.peaks[k]*scale);g.drawVerticalLine(x,mid-h,mid+h);}}
 g.setColour(t.colour.withAlpha(.8f));g.drawRoundedRectangle(clip.toFloat(),3,1);
 if(t.fadeInSamples>0){const int fadeWidth=juce::jlimit(0,clip.getWidth(),(int)((double)t.fadeInSamples/(sampleRate*16.0)*clip.getWidth()));juce::Path fade;fade.startNewSubPath((float)clip.getX(),(float)clip.getBottom());fade.lineTo((float)(clip.getX()+fadeWidth),(float)clip.getY());fade.lineTo((float)clip.getX(),(float)clip.getY());fade.closeSubPath();g.setColour(cyan.withAlpha(0.18f));g.fillPath(fade);g.setColour(cyan.withAlpha(0.85f));g.strokePath(fade,juce::PathStrokeType(1.2f));}
 if(t.fadeOutSamples>0){const int fadeWidth=juce::jlimit(0,clip.getWidth(),(int)((double)t.fadeOutSamples/(sampleRate*16.0)*clip.getWidth()));juce::Path fade;fade.startNewSubPath((float)clip.getRight(),(float)clip.getBottom());fade.lineTo((float)(clip.getRight()-fadeWidth),(float)clip.getY());fade.lineTo((float)clip.getRight(),(float)clip.getY());fade.closeSubPath();g.setColour(purple.withAlpha(0.18f));g.fillPath(fade);g.setColour(purple.withAlpha(0.85f));g.strokePath(fade,juce::PathStrokeType(1.2f));}
  g.setColour(juce::Colours::white.withAlpha(.8f));
  g.fillRect(clip.getX(), clip.getY(), 3, clip.getHeight());
  g.fillRect(clip.getRight()-3, clip.getY(), 3, clip.getHeight());
 for (const auto& point : t.gainAutomation)
 {
     const int px = clip.getX() + (int)((double)point.first/(sampleRate*16.0)*clip.getWidth());
     const int py = clip.getBottom() - (int)(point.second*clip.getHeight());
     g.setColour(juce::Colour(0xffffd166));
     g.fillEllipse((float)px-3.5f,(float)py-3.5f,7.0f,7.0f);
 }
}
void MainComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    const auto W = getWidth();
    const auto H = getHeight();

    // Deep graphite canvas with subtle blue ambient lighting.
    g.fillAll(juce::Colour(0xff080c13));
    juce::ColourGradient backdrop(juce::Colour(0xff111b2b), 0.0f, 70.0f,
                                  juce::Colour(0xff080c13), (float)W, (float)H, false);
    g.setGradientFill(backdrop);
    g.fillRect(bounds);

    const auto card = juce::Colour(0xff101824);
    const auto cardRaised = juce::Colour(0xff172334);
    const auto border = juce::Colour(0xff29394d);
    const auto textMain = juce::Colour(0xffe8f0fb);
    const auto textSoft = juce::Colour(0xff8fa1b8);

    // Header shell and brand mark.
    g.setColour(juce::Colour(0xff0d1520));
    g.fillRect(0, 0, W, 128);
    g.setColour(border.withAlpha(0.8f));
    g.drawHorizontalLine(127, 0.0f, (float)W);
    juce::ColourGradient logoGlow(cyan.withAlpha(0.20f), 0, 0, blue.withAlpha(0.01f), 210, 70, false);
    g.setGradientFill(logoGlow);
    g.fillRoundedRectangle(10.0f, 8.0f, 174.0f, 84.0f, 10.0f);
    g.setColour(cyan);
    g.fillRoundedRectangle(18.0f, 18.0f, 4.0f, 62.0f, 2.0f);
    g.setColour(textMain);
    g.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
    g.drawText("EC AUDIO", juce::Rectangle<int>(32, 25, 145, 26), juce::Justification::centredLeft);
    g.setColour(textSoft);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("PROFESSIONAL DIGITAL AUDIO WORKSTATION",
               juce::Rectangle<int>(33, 53, 145, 22), juce::Justification::centredLeft);

    // Compact Logic-inspired application menu strip.
    g.setColour(juce::Colour(0xff0a111d));
    g.fillRect(0,104,W,24);
    g.setColour(border.withAlpha(.8f));
    g.drawHorizontalLine(104,0.0f,(float)W);
    g.drawHorizontalLine(127,0.0f,(float)W);
    g.setColour(textSoft);
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    int menuX=18;
    for(const auto& item : juce::StringArray{"File","Edit","Track","Navigate","Record","Mix","View","Window","Help"})
    {
        const int width=item=="Navigate"?62:48;
        g.drawText(item,juce::Rectangle<int>(menuX,106,width,19),juce::Justification::centredLeft);
        menuX+=width;
    }
    g.setColour(cyan);
    g.drawText("SMART TEMPO",juce::Rectangle<int>(W-132,106,112,19),juce::Justification::centredRight);

    // Main work areas: dedicated library, arrangement, mixer and inspector.
    auto content = bounds.withTrimmedTop(136).reduced(10, 0);
    auto left = content.removeFromLeft(190);
    content.removeFromLeft(10);
    auto right = content.removeFromRight(292);
    content.removeFromRight(10);
    auto center = content;
    auto mixer = center.removeFromBottom(juce::jmax(205, H * 29 / 100));
    center.removeFromBottom(10);
    auto timeline = center;

    libraryArea = left;
    inspectorArea = right;
    mixerArea = mixer;
    timelineArea = timeline;

    auto drawPanel = [&](juce::Rectangle<int> r, const juce::String& title, juce::Colour accent)
    {
        g.setColour(card.withAlpha(0.98f));
        g.fillRoundedRectangle(r.toFloat(), 9.0f);
        g.setColour(border.withAlpha(0.85f));
        g.drawRoundedRectangle(r.toFloat(), 9.0f, 1.0f);
        g.setColour(accent);
        g.fillRoundedRectangle((float)r.getX() + 12.0f, (float)r.getY() + 13.0f, 3.0f, 15.0f, 1.5f);
        g.setColour(textMain);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText(title, juce::Rectangle<int>(r.getX()+23, r.getY()+10, r.getWidth()-34, 22),
                   juce::Justification::centredLeft);
    };

    // Track list inspired by the supplied Logic-style reference.
    drawPanel(left, "TRACKS", cyan);
    auto trackHeader = juce::Rectangle<int>(left.getX()+9,left.getY()+39,left.getWidth()-18,25);
    g.setColour(cardRaised); g.fillRoundedRectangle(trackHeader.toFloat(),5.0f);
    g.setColour(textSoft); g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.drawText("CHANNEL",trackHeader.reduced(8,0),juce::Justification::centredLeft);
    g.drawText("+",trackHeader.removeFromRight(24),juce::Justification::centred);
    int trackY=left.getY()+70;
    for(int i=0;i<(int)tracks.size();++i)
    {
        auto row=juce::Rectangle<int>(left.getX()+7,trackY,left.getWidth()-14,49);
        if(i==selectedTrack){g.setColour(blue.withAlpha(.19f));g.fillRoundedRectangle(row.toFloat(),6.0f);}
        g.setColour(tracks[(size_t)i]->colour);g.fillRoundedRectangle((float)row.getX()+3,(float)row.getY()+7,3.0f,35.0f,1.5f);
        g.setColour(textSoft);g.setFont(9.0f);
        g.drawText(juce::String(i+1),juce::Rectangle<int>(row.getX()+10,row.getY()+5,17,15),juce::Justification::centredLeft);
        g.setColour(textMain);g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(tracks[(size_t)i]->name.substring(0,17),juce::Rectangle<int>(row.getX()+29,row.getY()+4,row.getWidth()-64,19),juce::Justification::centredLeft);
        g.setColour(tracks[(size_t)i]->mute?amber:textSoft);g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawText("M",juce::Rectangle<int>(row.getX()+30,row.getY()+25,16,15),juce::Justification::centred);
        g.setColour(tracks[(size_t)i]->solo?cyan:textSoft);
        g.drawText("S",juce::Rectangle<int>(row.getX()+49,row.getY()+25,16,15),juce::Justification::centred);
        g.setColour(border);g.drawHorizontalLine(row.getBottom(),(float)row.getX()+5,(float)row.getRight()-5);
        trackY+=51;
        if(trackY>left.getBottom()-50)break;
    }
    if(tracks.empty()){g.setColour(textSoft);g.setFont(10.0f);g.drawText("Import audio to add tracks",left.reduced(14).withTrimmedTop(80),juce::Justification::centred);}
    g.setColour(textSoft);g.setFont(8.5f);
    g.drawText("⌘ I  IMPORT AUDIO",juce::Rectangle<int>(left.getX()+13,left.getBottom()-28,left.getWidth()-26,16),juce::Justification::centredLeft);

    // Arrangement: timeline ruler, track headers, vivid audio waveforms.
    drawPanel(timeline, "ARRANGEMENT", blue);
    auto ruler = timeline.withTrimmedTop(38).removeFromTop(32);
    g.setColour(cardRaised);
    g.fillRect(ruler);
    auto trackArea = timeline.withTrimmedTop(70).reduced(0, 3);
    auto headerWidth = 148;
    g.setColour(textSoft);
    g.setFont(9.0f);
    for (int bar=0; bar<32; ++bar)
    {
        const int x = trackArea.getX()+headerWidth+(bar*juce::jmax(1,trackArea.getWidth()-headerWidth)/32);
        g.setColour(border.withAlpha(0.7f));
        g.drawVerticalLine(x,(float)ruler.getY(),(float)timeline.getBottom()-5);
        if (bar%2==0)
        {
            g.setColour(textSoft);
            g.drawText(juce::String(1+bar), juce::Rectangle<int>(x+3,ruler.getY()+8,28,14),
                       juce::Justification::centredLeft);
        }
    }
    if (tracks.empty())
    {
        g.setColour(textSoft);
        g.setFont(14.0f);
        g.drawText("Drop audio files here or use  + TRACK  to build your session",
                   trackArea, juce::Justification::centred);
    }
    else
    {
        const int laneHeight = juce::jmax(58, trackArea.getHeight()/(int)tracks.size());
        for (int i=0; i<(int)tracks.size(); ++i)
            drawTrack(g, trackArea.removeFromTop(laneHeight), i);
    }

    // Lower editor pane: selected clip waveform above the mixer channel bank.
    drawPanel(mixer, "AUDIO EDITOR  /  MIXER", purple);
    auto editorWave = juce::Rectangle<int>(mixer.getX()+11,mixer.getY()+36,mixer.getWidth()-22,juce::jmax(48,mixer.getHeight()/3));
    g.setColour(cardRaised);g.fillRoundedRectangle(editorWave.toFloat(),7.0f);
    g.setColour(border);g.drawRoundedRectangle(editorWave.toFloat(),7.0f,1.0f);
    if(juce::isPositiveAndBelow(selectedTrack,(int)tracks.size()))
    {
        const auto& selected=*tracks[(size_t)selectedTrack];
        g.setColour(textMain);g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(selected.name,editorWave.reduced(9,4).removeFromTop(14),juce::Justification::centredLeft);
        if(!selected.peaks.empty())
        {
            const int mid=editorWave.getCentreY()+5;
            const float scale=(float)(editorWave.getHeight()-23)*.43f;
            g.setColour(selected.colour.withAlpha(.9f));
            for(int x=editorWave.getX()+8;x<editorWave.getRight()-8;++x)
            {
                const auto k=(size_t)juce::jlimit(0,(int)selected.peaks.size()-1,
                    (int)((double)(x-editorWave.getX()-8)/juce::jmax(1,editorWave.getWidth()-16)*selected.peaks.size()));
                const float h=juce::jmax(1.0f,selected.peaks[k]*scale);
                g.drawVerticalLine(x,mid-h,mid+h);
            }
        }
    }
    else
    {
        g.setColour(textSoft);g.setFont(10.0f);
        g.drawText("Select an audio region to view its waveform",editorWave,juce::Justification::centred);
    }
    auto strips = mixer.reduced(10).withTrimmedTop(editorWave.getBottom()-mixer.getY()+7);
    const int count = juce::jmin((int)tracks.size(), 8);
    const int stripCount = juce::jmax(1,count+1);
    const int gap = 7;
    const int stripWidth = count == 0 ? 174 : juce::jlimit(104, 142, (strips.getWidth()-gap*(stripCount-1))/stripCount);
    for (int i=0; i<stripCount; ++i)
    {
        auto r = juce::Rectangle<int>(strips.getX()+i*(stripWidth+gap),strips.getY(),
                                      stripWidth,strips.getHeight());
        g.setColour(cardRaised);
        g.fillRoundedRectangle(r.toFloat(),6.0f);
        g.setColour(border);
        g.drawRoundedRectangle(r.toFloat(),6.0f,1.0f);
        const bool master = i==count;
        const auto accent = master ? cyan : tracks[(size_t)i]->colour;
        g.setColour(accent);
        g.fillRoundedRectangle((float)r.getX()+1,(float)r.getY()+1,(float)r.getWidth()-2,3.0f,1.5f);
        g.setColour(textMain);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        const auto channelName = master ? juce::String("MASTER") : tracks[(size_t)i]->name.substring(0,12).toUpperCase();
        g.drawText(channelName, juce::Rectangle<int>(r.getX()+3,r.getY()+9,r.getWidth()-6,17),
                   juce::Justification::centred);
        g.setColour(textSoft);
        g.setFont(8.0f);
        g.drawText(master ? "STEREO OUT" : "EQ     COMP     FX",
                   juce::Rectangle<int>(r.getX()+2,r.getY()+28,r.getWidth()-4,14),
                   juce::Justification::centred);
        auto meter = juce::Rectangle<int>(r.getCentreX()-5,r.getY()+49,10,juce::jmax(35,r.getHeight()-93));
        g.setColour(juce::Colour(0xff0a111b));
        g.fillRoundedRectangle(meter.toFloat(),3.0f);
        juce::ColourGradient meterGradient(green,0,(float)meter.getBottom(),pink,0,(float)meter.getY(),false);
        g.setGradientFill(meterGradient);
        const float peakDb = master ? masterPeakDb.load(std::memory_order_relaxed)
            : tracks[(size_t)i]->meterPeak.load(std::memory_order_relaxed);
        const float level01 = juce::jlimit(0.0f,1.0f,juce::Decibels::decibelsToGain(peakDb));
        auto level = meter.withTrimmedTop((int)(meter.getHeight()*(1.0f-level01)));
        g.fillRoundedRectangle(level.toFloat(),3.0f);
        g.setColour(textSoft);
        g.setFont(8.5f);
        const auto db = master ? juce::String("0.0 dB") :
            juce::String(juce::Decibels::gainToDecibels(tracks[(size_t)i]->gain),1)+" dB  ·  PAN "+
            juce::String((int)std::round(tracks[(size_t)i]->pan*100));
        g.drawText(db, juce::Rectangle<int>(r.getX(),r.getBottom()-28,r.getWidth(),14),juce::Justification::centred);
        g.setColour(border);
        g.drawHorizontalLine(r.getBottom()-37,(float)r.getX()+7,(float)r.getRight()-7);
        g.setColour(textSoft);
        g.setFont(8.0f);
        g.drawText(master ? "LIMITER" : "M  S  FX",
                   juce::Rectangle<int>(r.getX(),r.getBottom()-20,r.getWidth(),12),juce::Justification::centred);
    }

    // Inspector with plugin rack visual framing. Native controls are positioned in resized().
    drawPanel(right, "INSPECTOR", pink);
    g.setColour(textSoft);
    g.setFont(8.5f);
    g.drawText("TRACK INSERTS  /  PROCESSING",
               juce::Rectangle<int>(right.getX()+13,right.getY()+34,right.getWidth()-26,16),
               juce::Justification::centredLeft);
    auto selectedName = tracks.empty() ? juce::String("No channel selected")
        : tracks[(size_t)juce::jlimit(0,(int)tracks.size()-1,selectedTrack)]->name;
    g.setColour(cardRaised);
    g.fillRoundedRectangle((float)right.getX()+10,(float)right.getY()+54,(float)right.getWidth()-20,32.0f,5.0f);
    g.setColour(textMain);
    g.setFont(10.0f);
    g.drawText(selectedName,juce::Rectangle<int>(right.getX()+19,right.getY()+58,right.getWidth()-38,23),
               juce::Justification::centredLeft);
    g.setColour(textSoft);
    g.setFont(8.0f);
    g.drawText("10 INSERT SLOTS  ·  AU / VST3",
               juce::Rectangle<int>(right.getX()+13,right.getY()+91,right.getWidth()-26,16),
               juce::Justification::centredLeft);

    // Playhead overlay.
    if (isPlaying && sampleRate > 0.0)
    {
        const int usable = juce::jmax(1,trackArea.getWidth()-headerWidth);
        const int x = timeline.getX()+headerWidth+(int)(playhead/(sampleRate*(240.0/124.0)*32.0)*usable)%usable;
        g.setColour(cyan.withAlpha(0.9f));
        g.drawVerticalLine(x,(float)timeline.getY()+38,(float)timeline.getBottom()-5);
        g.setColour(cyan);
        juce::Path head;
        head.addTriangle((float)x-5,(float)timeline.getY()+38,(float)x+5,(float)timeline.getY()+38,(float)x,(float)timeline.getY()+46);
        g.fillPath(head);
    }

    // Tiny professional footer / state line.
    g.setColour(textSoft.withAlpha(0.8f));
    g.setFont(8.5f);
    g.drawText("EC AUDIO ENGINE  •  SHIFT-CLICK SPLIT  •  DRAG CLIPS TO MOVE / TRIM",
               juce::Rectangle<int>(12,H-16,360,12),juce::Justification::centredLeft);
}
void MainComponent::resized()
{
    auto header = getLocalBounds().removeFromTop(128);
    auto top = header.removeFromTop(54).reduced(0, 5);
    top.removeFromLeft(190);
    importButton.setBounds(top.removeFromLeft(68).reduced(2,2));
    addTrackButton.setBounds(top.removeFromLeft(66).reduced(2,2));
    saveSessionButton.setBounds(top.removeFromLeft(58).reduced(2,2));
    loadSessionButton.setBounds(top.removeFromLeft(58).reduced(2,2));
    playButton.setButtonText("PLAY");
    stopButton.setButtonText("STOP");
    recordButton.setButtonText("REC");
    playButton.setBounds(top.removeFromLeft(48).reduced(2,2));
    stopButton.setBounds(top.removeFromLeft(48).reduced(2,2));
    recordButton.setBounds(top.removeFromLeft(48).reduced(2,2));
    exportButton.setBounds(top.removeFromRight(70).reduced(2,2));
    audioSettingsButton.setBounds(top.removeFromRight(88).reduced(2,2));
    inputMonitorButton.setBounds(top.removeFromRight(92).reduced(2,2));
    punchInButton.setBounds(top.removeFromRight(82).reduced(2,2));

    auto bottom = header.removeFromBottom(42).reduced(190, 2);
    masterLimiterButton.setBounds(bottom.removeFromLeft(82).reduced(2,2));
    masterCeilingSlider.setBounds(bottom.removeFromLeft(118).reduced(2,2));
    masterMeterLabel.setBounds(bottom.removeFromLeft(92).reduced(2,2));
    tempoLabel.setBounds(bottom.removeFromLeft(220).reduced(5,2));
    statusLabel.setBounds(bottom.reduced(8,2));
    brandLabel.setBounds(32,25,145,26);

    auto content = getLocalBounds().withTrimmedTop(136).reduced(10,0);
    content.removeFromLeft(190);
    content.removeFromLeft(10);
    auto inspector = content.removeFromRight(292);
    pluginCountLabel.setBounds(inspector.getX()+13,inspector.getY()+112,inspector.getWidth()-26,16);
    scanPluginsButton.setBounds(inspector.getX()+11,inspector.getY()+132,inspector.getWidth()-22,29);
    fadeInLabel.setBounds(inspector.getX()+13,inspector.getY()+168,58,18);
    fadeInSlider.setBounds(inspector.getX()+72,inspector.getY()+166,inspector.getWidth()-84,22);
    fadeOutLabel.setBounds(inspector.getX()+13,inspector.getY()+192,58,18);
    fadeOutSlider.setBounds(inspector.getX()+72,inspector.getY()+190,inspector.getWidth()-84,22);
    auxBusSelector.setBounds(inspector.getX()+12,inspector.getY()+218,inspector.getWidth()-24,24);
    auxSendLabel.setBounds(inspector.getX()+13,inspector.getY()+246,70,18);
    auxSendSlider.setBounds(inspector.getX()+80,inspector.getY()+244,inspector.getWidth()-94,22);
    auto slots = inspector.withTrimmedTop(276).reduced(11,0);
    const int slotHeight = juce::jmax(24,slots.getHeight()/10);
    for (int i=0;i<10;++i)
    {
        auto row = juce::Rectangle<int>(slots.getX(), slots.getY()+i*slotHeight,
                                        slots.getWidth(), juce::jmin(27,slotHeight-1));
        pluginEditButtons[(size_t)i]->setBounds(row.removeFromRight(42).reduced(1,0));
        pluginDownButtons[(size_t)i]->setBounds(row.removeFromRight(19).reduced(1,0));
        pluginUpButtons[(size_t)i]->setBounds(row.removeFromRight(19).reduced(1,0));
        pluginBypassButtons[(size_t)i]->setBounds(row.removeFromRight(39).reduced(1,0));
        pluginSlots[(size_t)i]->setBounds(row.reduced(1,0));
    }
}

void MainComponent::mouseDown (const juce::MouseEvent& e)
{
    auto p = e.getPosition();
    // The left track list is interactive: select a channel or toggle its M/S states.
    if (libraryArea.contains(p) && !tracks.empty())
    {
        const int rowY = libraryArea.getY()+70;
        const int rowHeight = 51;
        const int index = (p.y-rowY)/rowHeight;
        if (index>=0 && index<(int)tracks.size() && p.y<libraryArea.getBottom()-36)
        {
            selectedTrack=index;
            const int localX=p.x-libraryArea.getX();
            if(p.y>=rowY+20 && localX>=28 && localX<48)
                tracks[(size_t)index]->mute=!tracks[(size_t)index]->mute;
            else if(p.y>=rowY+20 && localX>=48 && localX<68)
                tracks[(size_t)index]->solo=!tracks[(size_t)index]->solo;
            refreshPluginSlotsForSelectedTrack();
            repaint();
            return;
        }
    }
    if (timelineArea.contains (p) && ! tracks.empty())
    {
        auto lanes = timelineArea.withTrimmedTop (70).reduced (0, 3);
        const int laneHeight = juce::jmax (58, lanes.getHeight() / (int) tracks.size());
        const int index = juce::jlimit (0, (int) tracks.size() - 1, (p.y - lanes.getY()) / laneHeight);
        if (selectedTrack != index) { selectedTrack = index; refreshPluginSlotsForSelectedTrack(); }
        if (e.mods.isAltDown() && p.x >= timelineArea.getX()+148)
        {
            auto& points = tracks[(size_t)index]->gainAutomation;
            const auto sample = (juce::int64)juce::jmax(0, p.x-(timelineArea.getX()+148))
                              * (juce::int64)(sampleRate*16.0)
                              / juce::jmax(1,timelineArea.getWidth()-148);
            const float value = juce::jlimit(0.0f,1.5f,
                1.0f-(float)(p.y-lanes.getY())/(float)juce::jmax(1,laneHeight));
            if(e.mods.isShiftDown()){auto& panPoints=tracks[(size_t)index]->panAutomation;const float panValue=juce::jlimit(-1.0f,1.0f,1.0f-2.0f*(float)(p.y-lanes.getY())/(float)juce::jmax(1,laneHeight));panPoints.emplace_back(sample,panValue);std::sort(panPoints.begin(),panPoints.end(),[](const auto& a,const auto& b){return a.first<b.first;});setStatus("PAN AUTOMATION POINT ADDED · ALT-SHIFT-CLICK");}
            else{points.emplace_back(sample,value);std::sort(points.begin(),points.end(),[](const auto& a,const auto& b){return a.first<b.first;});setStatus("GAIN AUTOMATION POINT ADDED · ALT-CLICK");}
            repaint();
            return;
        }
        const int localX = p.x - timelineArea.getX();
        if (localX >= 148 && e.mods.isShiftDown())
        {
            auto& original = *tracks[(size_t)index];
            const double samplesPerPixel = (sampleRate * 16.0) / juce::jmax(1, timelineArea.getWidth()-148);
            const auto clickedTimelineSample = (juce::int64)((p.x-(timelineArea.getX()+148))*samplesPerPixel);
            const double originalRate = original.source ? original.source->getAudioFormatReader()->sampleRate : sampleRate;
            const double originalClipProjectLength = (original.trimEndSamples-original.trimStartSamples)*sampleRate/juce::jmax(1.0,originalRate);
            if (clickedTimelineSample < original.timelineStartSamples || clickedTimelineSample >= original.timelineStartSamples+originalClipProjectLength)
            { setStatus("CLICK INSIDE THE CLIP TO SPLIT"); return; }
            const auto splitSourceSample = original.trimStartSamples + (juce::int64)((clickedTimelineSample - original.timelineStartSamples) * originalRate / juce::jmax(1.0, sampleRate));
            if (splitSourceSample > original.trimStartSamples && splitSourceSample < original.trimEndSamples)
            {
                auto reader = std::unique_ptr<juce::AudioFormatReader>(formats.createReaderFor(original.file));
                if (reader)
                {
                    auto right = std::make_unique<Track>();
                    right->file = original.file; right->name = original.name + " (Split)";
                    right->colour = original.colour.brighter(0.12f); right->peaks = original.peaks;
                    right->gain = original.gain; right->pan = original.pan; right->mute = original.mute; right->solo = original.solo;
                    right->trimStartSamples = splitSourceSample; right->trimEndSamples = original.trimEndSamples;
                    right->timelineStartSamples = original.timelineStartSamples + (juce::int64)((splitSourceSample-original.trimStartSamples)*sampleRate/juce::jmax(1.0, originalRate));
                    const double rightRate = reader->sampleRate;
                    right->source = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
                    right->transport.setSource(right->source.get(), 0, nullptr, rightRate);
                    right->transport.prepareToPlay(512, sampleRate);
                    original.trimEndSamples = splitSourceSample;
                    tracks.insert(tracks.begin()+index+1, std::move(right));
                    selectedTrack = index+1; refreshPluginSlotsForSelectedTrack();
                    setStatus("CLIP SPLIT · SHIFT-CLICK"); repaint(); return;
                }
            }
            setStatus("MOVE THE PLAYHEAD INSIDE THE CLIP TO SPLIT");
            return;
        }
        if (localX >= 148)
        {
            auto& track = *tracks[(size_t)index];
            const double samplesPerPixel = (sampleRate * 16.0) / juce::jmax(1, timelineArea.getWidth()-148);
            const int clipLeft = timelineArea.getX()+148+(int)(track.timelineStartSamples/samplesPerPixel);
            const double sourceRate = track.source ? track.source->getAudioFormatReader()->sampleRate : sampleRate;
            const int clipRight = clipLeft+(int)(((track.trimEndSamples-track.trimStartSamples)*sampleRate/juce::jmax(1.0,sourceRate))/samplesPerPixel);
            if (p.x < clipLeft-2 || p.x > clipRight+2) { repaint(); return; }
            if (std::abs(p.x-clipLeft) <= 9) { timelineDragMode=2; timelineDragOriginal=track.trimStartSamples; }
            else if (std::abs(p.x-clipRight) <= 9) { timelineDragMode=3; timelineDragOriginal=track.trimEndSamples; }
            else if(e.mods.isAltDown()){timelineDragMode=4;timelineDragOriginal=track.trimStartSamples;timelineDragOriginalEnd=track.trimEndSamples;setStatus("SLIP EDIT · ALT-DRAG CLIP CONTENT");}
            else { timelineDragMode=1;timelineDragOriginal=track.timelineStartSamples; }
            timelineDragTrack=index; timelineDragStartX=p.x;
            setStatus(timelineDragMode==1 ? "MOVE CLIP · DRAG" : "TRIM CLIP EDGE · DRAG");
        }
        if (localX < 132 && p.y >= lanes.getY())
        {
            if (localX < 48) tracks[(size_t) index]->mute = ! tracks[(size_t) index]->mute;
            else if (localX < 91) tracks[(size_t) index]->solo = ! tracks[(size_t) index]->solo;
        }
        repaint();
        return;
    }

    if (mixerArea.contains (p) && ! tracks.empty())
    {
        auto m = mixerArea.reduced (7).withTrimmedTop (30);
        const int count = juce::jmin ((int) tracks.size(), 8);
        const int channelWidth = count == 0 ? 174 : juce::jlimit (104, 142, (m.getWidth() - 7 * count) / (count + 1));
        const int index = (p.x - m.getX()) / channelWidth;
        if (index >= 0 && index < count)
        {
            draggingMixerTrack = index;
            if (selectedTrack != index) { selectedTrack = index; refreshPluginSlotsForSelectedTrack(); }
            mouseDrag (e);
        }
    }
}

void MainComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (timelineDragTrack >= 0 && timelineDragTrack < (int)tracks.size())
    {
        auto& track = *tracks[(size_t)timelineDragTrack];
        const double samplesPerPixel = (sampleRate * 16.0) / juce::jmax(1, timelineArea.getWidth()-148);
        const auto delta = (juce::int64)((e.x-timelineDragStartX)*samplesPerPixel);
        if (timelineDragMode==1)
            track.timelineStartSamples = juce::jmax((juce::int64)0, timelineDragOriginal+delta);
        else if (timelineDragMode==4)
        {
            const double sourceRate=track.source?track.source->getAudioFormatReader()->sampleRate:sampleRate;
            const auto sourceDelta=(juce::int64)(delta*sourceRate/juce::jmax(1.0,sampleRate));
            const auto length=timelineDragOriginalEnd-timelineDragOriginal;
            const auto maxStart=track.source?track.source->getAudioFormatReader()->lengthInSamples-length:timelineDragOriginal;
            track.trimStartSamples=juce::jlimit((juce::int64)0,maxStart,timelineDragOriginal+sourceDelta);
            track.trimEndSamples=track.trimStartSamples+length;
        }
        else if (timelineDragMode==2 || timelineDragMode==3)
        {
            const double sourceRate = track.source ? track.source->getAudioFormatReader()->sampleRate : sampleRate;
            const auto sourceDelta = (juce::int64)(delta * sourceRate / juce::jmax(1.0, sampleRate));
            if (timelineDragMode==2)
                track.trimStartSamples = juce::jlimit((juce::int64)0, track.trimEndSamples-1, timelineDragOriginal+sourceDelta);
            else if (track.source)
                track.trimEndSamples = juce::jlimit(track.trimStartSamples+1, (juce::int64)track.source->getAudioFormatReader()->lengthInSamples, timelineDragOriginal+sourceDelta);
        }
        track.timelineStarted=false; track.transport.stop();
        repaint(timelineArea);
        return;
    }
    if (draggingMixerTrack < 0 || draggingMixerTrack >= (int) tracks.size())
        return;
    auto m = mixerArea.reduced (7).withTrimmedTop (30);
    const int count = juce::jmin ((int) tracks.size(), 8);
    const int channelWidth = juce::jmax (75, m.getWidth() / (count + 1));
    const int top = m.getY() + 48;
    const int bottom = m.getBottom() - 26;
    const float value = juce::jlimit (0.0f, 1.0f, 1.0f - (float) (e.y - top) / (float) juce::jmax (1, bottom - top));
    tracks[(size_t) draggingMixerTrack]->gain = value;
    const int stripLeft = m.getX() + draggingMixerTrack * channelWidth;
    const float panValue = juce::jlimit(-1.0f, 1.0f,
        2.0f * (float)(e.x - stripLeft) / (float)juce::jmax(1, channelWidth) - 1.0f);
    tracks[(size_t) draggingMixerTrack]->pan = panValue;
    repaint (mixerArea);
}

void MainComponent::mouseUp (const juce::MouseEvent&)
{
    draggingMixerTrack = -1;
    timelineDragTrack = -1;
    timelineDragMode = 0;
}

void MainComponent::openPluginEditor(int slot)
{
    if (!juce::isPositiveAndBelow(slot, 10)) return;
    if (!juce::isPositiveAndBelow(selectedTrack, (int)tracks.size()))
    { setStatus("SELECT A TRACK FIRST"); return; }

    const juce::ScopedLock lock(pluginLock);
    auto& track = *tracks[(size_t)selectedTrack];
    auto& plugin = track.plugins[(size_t)slot];
    auto& editorWindow = track.pluginWindows[(size_t)slot];
    if (!plugin)
    { setStatus("LOAD A PLUGIN IN INSERT " + juce::String(slot + 1) + " FIRST"); return; }
    if (editorWindow)
    { editorWindow->setVisible(true); editorWindow->toFront(true); return; }
    if (!plugin->hasEditor())
    { setStatus("THIS PLUGIN DOES NOT PROVIDE AN EDITOR"); return; }

    auto* editor = plugin->createEditorIfNeeded();
    if (editor == nullptr)
    { setStatus("PLUGIN EDITOR COULD NOT BE CREATED"); return; }

    auto window = std::make_unique<juce::DocumentWindow>(
        track.name + " · " + plugin->getName(), juce::Colour(0xff101824),
        juce::DocumentWindow::closeButton);
    window->setUsingNativeTitleBar(true);
    window->setResizable(true, true);
    window->setContentOwned(editor, true);
    window->centreWithSize(juce::jmax(420, editor->getWidth()), juce::jmax(300, editor->getHeight()));
    window->setVisible(true);
    window->toFront(true);
    editorWindow = std::move(window);
    setStatus("PLUGIN EDITOR OPEN · " + track.name + " · INSERT " + juce::String(slot + 1));
}


void MainComponent::movePluginSlot(int slot, int direction)
{
    if (!juce::isPositiveAndBelow(slot, 10) || !juce::isPositiveAndBelow(selectedTrack,(int)tracks.size()))
        return;
    const int target = slot + (direction < 0 ? -1 : 1);
    if (!juce::isPositiveAndBelow(target, 10)) return;
    const juce::ScopedLock lock(pluginLock);
    auto& track = *tracks[(size_t)selectedTrack];
    if (!track.plugins[(size_t)slot]) return;
    std::swap(track.plugins[(size_t)slot],track.plugins[(size_t)target]);
    std::swap(track.pluginWindows[(size_t)slot],track.pluginWindows[(size_t)target]);
    std::swap(track.pluginSelection[(size_t)slot],track.pluginSelection[(size_t)target]);
    const bool sourceBypass=track.pluginBypassed[(size_t)slot].load(std::memory_order_relaxed);
    const bool targetBypass=track.pluginBypassed[(size_t)target].load(std::memory_order_relaxed);
    track.pluginBypassed[(size_t)slot].store(targetBypass,std::memory_order_relaxed);
    track.pluginBypassed[(size_t)target].store(sourceBypass,std::memory_order_relaxed);
    refreshPluginSlotsForSelectedTrack();
    setStatus("PLUGIN INSERT MOVED · "+juce::String(slot+1)+" → "+juce::String(target+1));
}

void MainComponent::removeSelectedTrack()
{
    if (!juce::isPositiveAndBelow(selectedTrack, (int) tracks.size()))
        return;
    auto& track = tracks[(size_t) selectedTrack];
    track->transport.stop();
    track->transport.setSource(nullptr);
    track->source.reset();
    tracks.erase(tracks.begin() + selectedTrack);
    selectedTrack = juce::jlimit(0, juce::jmax(0, (int) tracks.size() - 1), selectedTrack);
    refreshPluginSlotsForSelectedTrack();
    setStatus("TRACK REMOVED");
    repaint();
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    const auto code = key.getKeyCode();
    const bool command = key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown();
    if (code == juce::KeyPress::spaceKey && !command)
    {
        if (isPlaying) { for (auto& t : tracks) t->transport.stop(); isPlaying = false; setStatus("PAUSED"); }
        else { for (auto& t : tracks) t->transport.start(); isPlaying = true; setStatus("PLAYING"); }
        return true;
    }
    if (command && (code == 'i' || code == 'I')) { importFiles(); return true; }
    if (command && (code == 'e' || code == 'E')) { exportMix(); return true; }
    if (command && (code == 'd' || code == 'D'))
    {
        if (juce::isPositiveAndBelow(selectedTrack, (int) tracks.size()))
        {
            const auto file = tracks[(size_t) selectedTrack]->file;
            addFile(file);
            setStatus("TRACK DUPLICATED");
        }
        return true;
    }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
    {
        removeSelectedTrack();
        return true;
    }
    if (!command && (code == 'm' || code == 'M') && juce::isPositiveAndBelow(selectedTrack, (int) tracks.size()))
    {
        tracks[(size_t) selectedTrack]->mute = !tracks[(size_t) selectedTrack]->mute;
        repaint(); return true;
    }
    if (!command && (code == 's' || code == 'S') && juce::isPositiveAndBelow(selectedTrack, (int) tracks.size()))
    {
        tracks[(size_t) selectedTrack]->solo = !tracks[(size_t) selectedTrack]->solo;
        repaint(); return true;
    }
    return false;
}

void MainComponent::refreshPluginSlotsForSelectedTrack()
{
    refreshTrackAuxControls();
    for (int i = 0; i < 10; ++i)
    {
        const int selection = juce::isPositiveAndBelow(selectedTrack, (int)tracks.size())
            ? tracks[(size_t)selectedTrack]->pluginSelection[(size_t)i] : 1;
        pluginSlots[(size_t)i]->setSelectedId(selection, juce::dontSendNotification);
        const bool bypassed = juce::isPositiveAndBelow(selectedTrack,(int)tracks.size())
            && tracks[(size_t)selectedTrack]->pluginBypassed[(size_t)i].load(std::memory_order_relaxed);
        pluginBypassButtons[(size_t)i]->setToggleState(bypassed,juce::dontSendNotification);
        pluginBypassButtons[(size_t)i]->setButtonText(bypassed?"BYP":"ON");
        pluginBypassButtons[(size_t)i]->setEnabled(selection>1);
        pluginEditButtons[(size_t)i]->setEnabled(selection>1);
        pluginUpButtons[(size_t)i]->setEnabled(selection>1 && i>0);
        pluginDownButtons[(size_t)i]->setEnabled(selection>1 && i<9);
    }
    repaint(inspectorArea);
}
