#include "MainComponent.h"

namespace {
const juce::Colour bg{0xff090d14}, panel{0xff111722}, panel2{0xff182231}, line{0xff263447}, muted{0xff8392a8};
const juce::Colour cyan{0xff28c7df}, blue{0xff4e8de8}, purple{0xff9865e8}, pink{0xffd653b4}, green{0xff54b98a}, amber{0xffd59a4c};
const juce::Colour palette[]{cyan,blue,purple,pink,green,amber};
void buttonStyle(juce::TextButton& b, juce::Colour c){b.setColour(juce::TextButton::buttonColourId,c);b.setColour(juce::TextButton::textColourOffId,juce::Colours::white);b.setColour(juce::TextButton::buttonOnColourId,c.brighter(.2f));}
}
MainComponent::MainComponent(){
 formats.registerBasicFormats();
 for(auto* b:{&importButton,&addTrackButton,&playButton,&stopButton,&recordButton,&exportButton}) addAndMakeVisible(b);
 buttonStyle(importButton,panel2);buttonStyle(addTrackButton,panel2);buttonStyle(playButton,juce::Colour(0xff126f80));buttonStyle(stopButton,panel2);buttonStyle(recordButton,juce::Colour(0xffa83d55));buttonStyle(exportButton,juce::Colour(0xff315c75));
 addAndMakeVisible(statusLabel);addAndMakeVisible(tempoLabel);addAndMakeVisible(brandLabel);
 addAndMakeVisible(scanPluginsButton);addAndMakeVisible(pluginCountLabel);
 pluginFormats.addDefaultFormats();
 pluginCountLabel.setText("0 PLUGINS FOUND",juce::dontSendNotification);
 pluginCountLabel.setColour(juce::Label::textColourId,muted);pluginCountLabel.setFont(juce::Font(juce::FontOptions(9.0f)));
 buttonStyle(scanPluginsButton,juce::Colour(0xff315c75));scanPluginsButton.onClick=[this]{scanPlugins();};
 for(int i=0;i<10;++i){pluginSlots[(size_t)i]=std::make_unique<juce::ComboBox>();addAndMakeVisible(*pluginSlots[(size_t)i]);pluginSlots[(size_t)i]->addItem("Empty insert",1);pluginSlots[(size_t)i]->setSelectedId(1,juce::dontSendNotification);pluginSlots[(size_t)i]->onChange=[this,i]{pluginSlotChanged(i,pluginSlots[(size_t)i]->getSelectedId());};}
 brandLabel.setText("EC AUDIO",juce::dontSendNotification);brandLabel.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));brandLabel.setColour(juce::Label::textColourId,juce::Colours::white);
 tempoLabel.setText("124.00 BPM     4/4     48 kHz     24 bit",juce::dontSendNotification);tempoLabel.setColour(juce::Label::textColourId,juce::Colours::white);tempoLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
 statusLabel.setText("READY  ·  Import audio to start your session",juce::dontSendNotification);statusLabel.setColour(juce::Label::textColourId,muted);statusLabel.setFont(juce::Font(juce::FontOptions(10.0f)));
 importButton.onClick=[this]{importFiles();};addTrackButton.onClick=[this]{importFiles();};playButton.onClick=[this]{if(tracks.empty()){setStatus("Import audio first.");return;}for(auto& t:tracks)t->transport.start();isPlaying=true;setStatus("PLAYING  ·  "+juce::String(tracks.size())+" tracks");};
 stopButton.onClick=[this]{stopAll();setStatus("STOPPED");};
 recordButton.onClick=[this]{setStatus("Input recording engine is the next implementation milestone.");};
 exportButton.onClick=[this]{exportMix();};
 setAudioChannels(0,2);setSize(1600,980);startTimerHz(24);
}
MainComponent::~MainComponent(){stopTimer();shutdownAudio();stopAll();for(auto& t:tracks){t->transport.setSource(nullptr);t->source.reset();}}
void MainComponent::prepareToPlay(int block,double rate){sampleRate=rate;scratch.setSize(2,block);for(auto& t:tracks)t->transport.prepareToPlay(block,rate);}
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info){
 info.clearActiveBufferRegion();bool solo=false;for(auto& t:tracks)solo|=t->solo;
 if(scratch.getNumSamples()<info.numSamples)scratch.setSize(2,info.numSamples,false,false,true);
 for(auto& t:tracks){if(!t->source||t->mute||(solo&&!t->solo))continue;scratch.clear();t->transport.getNextAudioBlock({&scratch,0,info.numSamples});
 float l=t->gain*(t->pan>0?1.0f-t->pan:1.0f),r=t->gain*(t->pan<0?1.0f+t->pan:1.0f);
 if(info.buffer->getNumChannels()>0)info.buffer->addFrom(0,info.startSample,scratch,0,0,info.numSamples,l);
 if(info.buffer->getNumChannels()>1)info.buffer->addFrom(1,info.startSample,scratch,1,0,info.numSamples,r);}
 {
     const juce::ScopedLock lock(pluginLock);
     juce::MidiBuffer midi;
     for (auto& plugin : pluginInstances)
         if (plugin) plugin->processBlock(*info.buffer, midi);
 }
 info.buffer->applyGain(info.startSample,info.numSamples,.85f);if(isPlaying)playhead+=info.numSamples;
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
 t->source=std::make_unique<juce::AudioFormatReaderSource>(reader.release(),true);t->transport.setSource(t->source.get(),0,nullptr,rate);t->transport.prepareToPlay(512,sampleRate);
 tracks.push_back(std::move(t));selectedTrack=(int)tracks.size()-1;setStatus("IMPORTED  ·  "+f.getFileName());repaint();
}
void MainComponent::stopAll(){for(auto& t:tracks){t->transport.stop();t->transport.setPosition(0);}isPlaying=false;playhead=0;repaint();}
void MainComponent::exportMix(){
 if(tracks.empty()){setStatus("Nothing to export.");return;}
 auto chooser=std::make_shared<juce::FileChooser>("Export stereo WAV",juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("EC Audio Daw Mix.wav"),"*.wav");
 chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[this,chooser](const juce::FileChooser& fc){
  auto file=fc.getResult();if(file==juce::File())return;if(file.getFileExtension().isEmpty())file=file.withFileExtension(".wav");
  constexpr double outRate=44100;constexpr int block=2048;juce::WavAudioFormat wav;auto stream=file.createOutputStream();if(!stream){setStatus("Cannot create export file.");return;}
  std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),outRate,2,24,{},0));if(!writer){setStatus("Cannot create WAV writer.");return;}
  std::vector<std::unique_ptr<juce::AudioFormatReaderSource>> src;std::vector<std::unique_ptr<juce::AudioTransportSource>> players;juce::int64 longest=0;
  for(auto& t:tracks){std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(t->file));if(!rd)continue;longest=juce::jmax(longest,(juce::int64)(rd->lengthInSamples*outRate/rd->sampleRate));auto s=std::make_unique<juce::AudioFormatReaderSource>(rd.release(),true);auto p=std::make_unique<juce::AudioTransportSource>();auto rate=s->getAudioFormatReader()->sampleRate;p->setSource(s.get(),0,nullptr,rate);p->prepareToPlay(block,outRate);p->start();src.push_back(std::move(s));players.push_back(std::move(p));}
  juce::AudioBuffer<float> mix(2,block),tmp(2,block);bool anySolo=false;for(auto& t:tracks)anySolo|=t->solo;
  for(juce::int64 pos=0;pos<longest;pos+=block){int n=(int)juce::jmin((juce::int64)block,longest-pos);mix.clear();for(size_t i=0;i<players.size();++i){auto& t=*tracks[i];if(t.mute||(anySolo&&!t.solo))continue;tmp.clear();players[i]->getNextAudioBlock({&tmp,0,n});mix.addFrom(0,0,tmp,0,0,n,t.gain*(t.pan>0?1-t.pan:1));mix.addFrom(1,0,tmp,1,0,n,t.gain*(t.pan<0?1+t.pan:1));}mix.applyGain(0,n,.85f);writer->writeFromAudioSampleBuffer(mix,0,n);}
  writer.reset();setStatus("EXPORTED  ·  "+file.getFileName());
 });
}
void MainComponent::timerCallback(){if(isPlaying)repaint(timelineArea);}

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
    setStatus("PLUGIN SCAN COMPLETE · " + juce::String(pluginDescriptions.size()) + " AU / VST3 plugins");
}

void MainComponent::pluginSlotChanged(int slot, int itemId)
{
    if (slot < 0 || slot >= 10) return;
    const juce::ScopedLock lock(pluginLock);
    if (itemId <= 1)
    {
        pluginInstances[(size_t)slot].reset();
        setStatus("INSERT " + juce::String(slot + 1) + " CLEARED");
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
    pluginInstances[(size_t)slot] = std::move(instance);
    setStatus("PLUGIN SELECTED · " + pluginDescriptions.getReference(index).name);
}
void MainComponent::drawTrack(juce::Graphics& g,juce::Rectangle<int> a,int i){
 auto& t=*tracks[(size_t)i];g.setColour(i%2?juce::Colour(0xff121a25):juce::Colour(0xff151d29));g.fillRect(a);g.setColour(line);g.drawHorizontalLine(a.getBottom(),(float)a.getX(),(float)a.getRight());
 auto head=a.removeFromLeft(132);g.setColour(t.colour);g.fillRect(head.getX(),head.getY(),3,head.getHeight());g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));g.drawText(t.name.substring(0,18),head.reduced(9,5).removeFromTop(22),juce::Justification::centredLeft);
 g.setFont(9);g.setColour(t.mute?amber:muted);g.drawText(t.mute?"MUTE":"M", juce::Rectangle<int>(head.getX()+10, head.getBottom()-20, 30, 14), juce::Justification::centredLeft);g.setColour(t.solo?cyan:muted);g.drawText(t.solo?"SOLO":"S", juce::Rectangle<int>(head.getX()+49, head.getBottom()-20, 35, 14), juce::Justification::centredLeft);
 auto clip=a.reduced(5,8);g.setColour(t.colour.withAlpha(.13f));g.fillRoundedRectangle(clip.toFloat(),3);g.setColour(t.colour.withAlpha(.9f));
 if(!t.peaks.empty()){int mid=clip.getCentreY();float scale=clip.getHeight()*.44f;for(int x=clip.getX()+2;x<clip.getRight()-2;++x){auto k=(size_t)juce::jlimit(0,(int)t.peaks.size()-1,(int)((double)(x-clip.getX())/juce::jmax(1,clip.getWidth())*t.peaks.size()));float h=juce::jmax(1.0f,t.peaks[k]*scale);g.drawVerticalLine(x,mid-h,mid+h);}}
 g.setColour(t.colour.withAlpha(.8f));g.drawRoundedRectangle(clip.toFloat(),3,1);
}
void MainComponent::paint(juce::Graphics& g){
 g.fillAll(bg);g.setColour(panel);g.fillRect(0,0,getWidth(),68);g.setColour(line);g.drawHorizontalLine(67,0,(float)getWidth());
 g.setColour(cyan);g.fillRoundedRectangle(12,13,4,40,2);g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(18.0f).withStyle("Bold")));g.drawText("EC AUDIO", juce::Rectangle<int>(25, 7, 145, 25), juce::Justification::centredLeft);g.setColour(muted);g.setFont(9);g.drawText("DAW  /  VOCAL PRODUCTION", juce::Rectangle<int>(26, 34, 180, 16), juce::Justification::centredLeft);
 auto c=getLocalBounds().withTrimmedTop(68).reduced(9);auto left=c.removeFromLeft(196);auto right=c.removeFromRight(246);auto center=c;auto mixer=center.removeFromBottom(juce::jmax(245,getHeight()/3));auto timeline=center;
 libraryArea=left;inspectorArea=right;mixerArea=mixer;timelineArea=timeline;
 g.setColour(panel);for(auto r:{left,right,mixer,timeline})g.fillRoundedRectangle(r.toFloat(),5);
 // Library panel, similar to supplied DAW screenshot.
 g.setColour(cyan);g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));g.drawText("LIBRARY", juce::Rectangle<int>(left.getX()+12, left.getY()+10, 100, 20), juce::Justification::centredLeft);
 g.setColour(panel2);g.fillRoundedRectangle(left.getX()+9,left.getY()+36,left.getWidth()-18,25,4);g.setColour(muted);g.setFont(10);g.drawText("⌕  Search", juce::Rectangle<int>(left.getX()+17, left.getY()+40, left.getWidth()-30, 17), juce::Justification::centredLeft);
 juce::StringArray cats{"All","Drums","Loops","One Shots","Bass","Synth","Pad","Vocal","FX","MIDI"};int y=left.getY()+73;for(int i=0;i<cats.size();++i){g.setColour(i==7?cyan:muted);g.drawText("›  "+cats[i], juce::Rectangle<int>(left.getX()+13, y, left.getWidth()-25, 19), juce::Justification::centredLeft);y+=22;}
 g.setColour(line);g.drawHorizontalLine(y+5,left.getX()+9,left.getRight()-9);g.setColour(muted);g.setFont(9);g.drawText("PROJECT FILES", juce::Rectangle<int>(left.getX()+12, y+14, left.getWidth()-24, 17), juce::Justification::centredLeft);y+=36;
 for(auto& t:tracks){if(y>left.getBottom()-18)break;g.setColour(t->colour);g.fillRect(left.getX()+13,y+7,25,3);g.setColour(juce::Colours::white);g.setFont(9);g.drawText(t->name.substring(0,22), juce::Rectangle<int>(left.getX()+47, y, left.getWidth()-55, 18), juce::Justification::centredLeft);y+=22;}
 // Arrangement ruler and wave tracks.
 g.setColour(panel2);g.fillRect(timeline.getX(),timeline.getY(),timeline.getWidth(),38);g.setColour(muted);g.setFont(9);auto ruler=timeline.withTrimmedLeft(132).withTrimmedTop(4).withHeight(28).reduced(4,0);
 for(int i=0;i<16;++i){int x=ruler.getX()+i*ruler.getWidth()/16;g.setColour(line);g.drawVerticalLine(x,timeline.getY(),timeline.getBottom());g.setColour(muted);g.drawText(juce::String(1+i*4), juce::Rectangle<int>(x+3, ruler.getY()+4, 25, 14), juce::Justification::centredLeft);}
 auto lanes=timeline.withTrimmedTop(38).reduced(0,2);if(tracks.empty()){g.setColour(muted);g.setFont(13);g.drawText("Import audio to begin your session",lanes,juce::Justification::centred);}else{int h=juce::jmax(58,lanes.getHeight()/(int)tracks.size());for(int i=0;i<(int)tracks.size();++i)drawTrack(g,lanes.removeFromTop(h),i);}
 // Mixer: individual channel strips.
 g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));g.drawText("MIXER", juce::Rectangle<int>(mixer.getX()+12, mixer.getY()+8, 90, 18), juce::Justification::centredLeft);auto m=mixer.reduced(7).withTrimmedTop(30);int count=juce::jmin((int)tracks.size(),8);if(count==0){g.setColour(muted);g.setFont(10);g.drawText("Track channels appear here after importing audio.",m,juce::Justification::centred);}else{int w=juce::jmax(75,m.getWidth()/(count+1));for(int i=0;i<count;++i){auto r=juce::Rectangle<int>(m.getX()+i*w+3,m.getY(),w-6,m.getHeight());auto& t=*tracks[(size_t)i];g.setColour(panel2);g.fillRoundedRectangle(r.toFloat(),4);g.setColour(t.colour);g.fillRect(r.getX(),r.getY(),r.getWidth(),3);g.setColour(juce::Colours::white);g.setFont(9);g.drawText(t.name.substring(0,10), juce::Rectangle<int>(r.getX()+3, r.getY()+8, r.getWidth()-6, 17), juce::Justification::centred);g.setColour(muted);g.drawText("EQ   COMP   FX", juce::Rectangle<int>(r.getX()+2, r.getY()+29, r.getWidth()-4, 15), juce::Justification::centred);auto meter=r.reduced(r.getWidth()/3,55);g.setColour(line);g.fillRoundedRectangle(meter.toFloat(),3);auto fill=meter;fill.removeFromTop((int)(meter.getHeight()*(1-t.gain)));g.setColour(t.colour);g.fillRoundedRectangle(fill.toFloat(),3);g.setColour(muted);g.drawText(juce::String(juce::Decibels::gainToDecibels(t.gain),1)+" dB", juce::Rectangle<int>(r.getX(), r.getBottom()-20, r.getWidth(), 14), juce::Justification::centred);}auto r=juce::Rectangle<int>(m.getX()+count*w+3,m.getY(),w-6,m.getHeight());g.setColour(panel2);g.fillRoundedRectangle(r.toFloat(),4);g.setColour(cyan);g.fillRect(r.getX(),r.getY(),r.getWidth(),3);g.setColour(juce::Colours::white);g.drawText("MASTER", juce::Rectangle<int>(r.getX(), r.getY()+8, r.getWidth(), 18), juce::Justification::centred);g.setColour(cyan);g.drawText("STEREO OUT",r,juce::Justification::centred);}
 // Inspector cards, like reference.
 g.setColour(cyan);g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));g.drawText("PLUGIN RACK · 10 INSERTS", juce::Rectangle<int>(right.getX()+12, right.getY()+10, right.getWidth()-24, 20), juce::Justification::centredLeft);g.setColour(muted);g.setFont(9);g.drawText(tracks.empty()?"No Selection":tracks[(size_t)juce::jlimit(0,(int)tracks.size()-1,selectedTrack)]->name, juce::Rectangle<int>(right.getX()+12, right.getY()+34, right.getWidth()-24, 18), juce::Justification::centredLeft);
 g.setColour(muted);g.setFont(9);g.drawText("SELECT A PLUGIN FOR EACH INSERT", juce::Rectangle<int>(right.getX()+12, right.getY()+34, right.getWidth()-24, 16), juce::Justification::centredLeft);
 if(isPlaying){g.setColour(juce::Colours::white.withAlpha(.7f));int x=timeline.getX()+132+(int)(playhead/(sampleRate*16.0)*(timeline.getWidth()-145))%juce::jmax(1,timeline.getWidth()-145);g.drawVerticalLine(x,timeline.getY(),timeline.getBottom());}
}
void MainComponent::resized(){auto h=getLocalBounds().removeFromTop(68);h.removeFromLeft(210);importButton.setBounds(h.removeFromLeft(82).reduced(2,17));addTrackButton.setBounds(h.removeFromLeft(82).reduced(2,17));playButton.setBounds(h.removeFromLeft(39).reduced(2,15));stopButton.setBounds(h.removeFromLeft(39).reduced(2,15));recordButton.setBounds(h.removeFromLeft(39).reduced(2,15));exportButton.setBounds(h.removeFromRight(75).reduced(2,17));tempoLabel.setBounds(h.removeFromRight(245).reduced(4,17));statusLabel.setBounds(h.reduced(8,17));brandLabel.setBounds(24,7,160,24);
 auto inspector=getLocalBounds().withTrimmedTop(68).reduced(9).removeFromRight(246);
 pluginCountLabel.setBounds(inspector.getX()+10,inspector.getY()+33,inspector.getWidth()-20,16);
 scanPluginsButton.setBounds(inspector.getX()+9,inspector.getY()+51,inspector.getWidth()-18,27);
 auto slots=inspector.withTrimmedTop(84).reduced(9,0);
 int slotHeight=juce::jmax(28,slots.getHeight()/10);
 for(int i=0;i<10;++i)pluginSlots[(size_t)i]->setBounds(slots.getX(),slots.getY()+i*slotHeight,slots.getWidth(),juce::jmin(28,slotHeight-2));
}

void MainComponent::mouseDown (const juce::MouseEvent& e)
{
    auto p = e.getPosition();
    if (timelineArea.contains (p) && ! tracks.empty())
    {
        auto lanes = timelineArea.withTrimmedTop (38).reduced (0, 2);
        const int laneHeight = juce::jmax (58, lanes.getHeight() / (int) tracks.size());
        const int index = juce::jlimit (0, (int) tracks.size() - 1, (p.y - lanes.getY()) / laneHeight);
        selectedTrack = index;
        const int localX = p.x - timelineArea.getX();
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
        const int channelWidth = juce::jmax (75, m.getWidth() / (count + 1));
        const int index = (p.x - m.getX()) / channelWidth;
        if (index >= 0 && index < count)
        {
            draggingMixerTrack = index;
            selectedTrack = index;
            mouseDrag (e);
        }
    }
}

void MainComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingMixerTrack < 0 || draggingMixerTrack >= (int) tracks.size())
        return;
    auto m = mixerArea.reduced (7).withTrimmedTop (30);
    const int count = juce::jmin ((int) tracks.size(), 8);
    const int channelWidth = juce::jmax (75, m.getWidth() / (count + 1));
    const int top = m.getY() + 48;
    const int bottom = m.getBottom() - 26;
    const float value = juce::jlimit (0.0f, 1.0f, 1.0f - (float) (e.y - top) / (float) juce::jmax (1, bottom - top));
    tracks[(size_t) draggingMixerTrack]->gain = value;
    repaint (mixerArea);
}

void MainComponent::mouseUp (const juce::MouseEvent&)
{
    draggingMixerTrack = -1;
}
