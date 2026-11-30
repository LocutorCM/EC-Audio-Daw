#include "MainComponent.h"

namespace
{
    const juce::Colour bg       (0xff0d1016);
    const juce::Colour panel    (0xff151a23);
    const juce::Colour panel2   (0xff1c2330);
    const juce::Colour line     (0xff2a3444);
    const juce::Colour muted    (0xff8793a5);
    const juce::Colour cyan     (0xff35c9df);
    const juce::Colour purple   (0xffa66be8);
    const juce::Colour blue     (0xff548fe8);
    const juce::Colour magenta  (0xffd65bb7);
}

MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();
    addAndMakeVisible (importButton);
    addAndMakeVisible (playButton);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (recordButton);
    addAndMakeVisible (statusLabel);
    addAndMakeVisible (timeLabel);

    auto styleButton = [] (juce::TextButton& b, juce::Colour colour)
    {
        b.setColour (juce::TextButton::buttonColourId, colour);
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        b.setColour (juce::TextButton::buttonOnColourId, colour.brighter (0.2f));
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    };
    styleButton (importButton, panel2);
    styleButton (playButton, juce::Colour (0xff167f91));
    styleButton (stopButton, panel2);
    styleButton (recordButton, juce::Colour (0xffa83d55));

    importButton.onClick = [this]
    {
        auto chooser = std::make_shared<juce::FileChooser> ("Import audio file");
        chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();
                                  if (file.existsAsFile())
                                      loadAudioFile (file);
                              });
    };
    playButton.onClick = [this] { transport.start(); };
    stopButton.onClick = [this] { transport.stop(); transport.setPosition (0.0); };
    recordButton.setEnabled (false);
    recordButton.setTooltip ("Audio recording is part of the next development stage.");

    statusLabel.setText ("READY  ·  Import an audio file to begin", juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, muted);
    statusLabel.setFont (juce::Font (12.0f));
    timeLabel.setText ("120.00 BPM    4/4    48 kHz", juce::dontSendNotification);
    timeLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    timeLabel.setFont (juce::Font (13.0f, juce::Font::bold));

    setAudioChannels (0, 2);
    setSize (1440, 900);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
    transport.setSource (nullptr);
    readerSource.reset();
}

void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    transport.prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    transport.getNextAudioBlock (bufferToFill);
}

void MainComponent::releaseResources()
{
    transport.releaseResources();
}

void MainComponent::loadAudioFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
    {
        statusLabel.setText ("Could not open this audio file.", juce::dontSendNotification);
        return;
    }

    auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader.release(), true);
    transport.stop();
    transport.setSource (newSource.get(), 0, nullptr, newSource->getAudioFormatReader()->sampleRate);
    readerSource = std::move (newSource);
    currentFile = file;
    statusLabel.setText ("LOADED  ·  " + file.getFileName(), juce::dontSendNotification);
    repaint();
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*) {}

void MainComponent::drawTrackLane (juce::Graphics& g, juce::Rectangle<int> area,
                                   const juce::String& name, juce::Colour colour, int index)
{
    g.setColour (index % 2 == 0 ? juce::Colour (0xff171d27) : juce::Colour (0xff141a23));
    g.fillRect (area);
    g.setColour (line);
    g.drawHorizontalLine (area.getBottom(), (float) area.getX(), (float) area.getRight());
    g.setColour (muted);
    g.setFont (11.0f);
    g.drawText (name, area.removeFromLeft (95).reduced (10, 0), juce::Justification::centredLeft);

    auto clip = area.reduced (5, 12);
    clip.setWidth (juce::jmax (40, clip.getWidth() - 24));
    g.setColour (colour.withAlpha (0.20f));
    g.fillRoundedRectangle (clip.toFloat(), 4.0f);
    g.setColour (colour.withAlpha (0.85f));
    g.drawRoundedRectangle (clip.toFloat(), 4.0f, 1.0f);

    juce::Random random (index * 91 + 7);
    auto mid = clip.getCentreY();
    g.setColour (colour.withAlpha (0.85f));
    for (int x = clip.getX() + 4; x < clip.getRight() - 3; x += 4)
    {
        auto h = random.nextInt (juce::Range<int> (3, juce::jmax (4, clip.getHeight() - 3)));
        g.drawVerticalLine (x, (float) (mid - h / 2), (float) (mid + h / 2));
    }
}

void MainComponent::drawMixerChannel (juce::Graphics& g, juce::Rectangle<int> area,
                                      const juce::String& name, juce::Colour colour, float level)
{
    g.setColour (panel);
    g.fillRoundedRectangle (area.toFloat(), 5.0f);
    g.setColour (line);
    g.drawRoundedRectangle (area.toFloat(), 5.0f, 1.0f);
    g.setColour (colour);
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 3);
    g.setColour (juce::Colours::white);
    g.setFont (11.0f);
    g.drawText (name, area.removeFromTop (28).reduced (5, 0), juce::Justification::centred);
    g.setColour (muted);
    g.setFont (9.0f);
    g.drawText ("EQ   COMP   FX", area.removeFromTop (22), juce::Justification::centred);
    auto meter = area.removeFromBottom (area.getHeight() - 45).reduced (area.getWidth() / 3, 3);
    g.setColour (juce::Colour (0xff263443));
    g.fillRoundedRectangle (meter.toFloat(), 3.0f);
    auto filled = meter;
    filled.removeFromTop ((int) (meter.getHeight() * (1.0f - level)));
    g.setColour (colour);
    g.fillRoundedRectangle (filled.toFloat(), 3.0f);
    g.setColour (muted);
    g.drawText ("-12", area.removeFromBottom (18), juce::Justification::centred);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto bounds = getLocalBounds();

    // Header / transport
    g.setColour (panel);
    g.fillRect (0, 0, getWidth(), 62);
    g.setColour (line);
    g.drawHorizontalLine (61, 0.0f, (float) getWidth());
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (19.0f, juce::Font::bold));
    g.drawText ("EC AUDIO", 18, 8, 125, 25, juce::Justification::centredLeft);
    g.setColour (cyan);
    g.setFont (10.0f);
    g.drawText ("DAW  ·  VOCAL PRODUCTION", 19, 32, 190, 16, juce::Justification::centredLeft);

    auto content = bounds.withTrimmedTop (62).reduced (10);
    auto left = content.removeFromLeft (190);
    auto right = content.removeFromRight (245);
    auto centre = content;
    auto bottom = centre.removeFromBottom (getHeight() * 0.34f);
    auto timeline = centre;

    libraryBounds = left;
    inspectorBounds = right;
    timelineBounds = timeline;
    mixerBounds = bottom;

    g.setColour (panel);
    g.fillRoundedRectangle (left.toFloat(), 6.0f);
    g.fillRoundedRectangle (right.toFloat(), 6.0f);
    g.fillRoundedRectangle (timeline.toFloat(), 6.0f);
    g.fillRoundedRectangle (bottom.toFloat(), 6.0f);

    // Library
    g.setColour (cyan);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("LIBRARY", left.reduced (12).removeFromTop (30), juce::Justification::centredLeft);
    g.setColour (muted);
    g.setFont (11.0f);
    juce::StringArray libraryItems { "All Files", "Drums", "Instrumentals", "Bass", "Synth", "Vocals", "FX", "Recordings" };
    int ly = left.getY() + 48;
    for (auto item : libraryItems)
    {
        g.setColour (item == "Vocals" ? cyan : muted);
        g.drawText ("›   " + item, left.getX() + 12, ly, left.getWidth() - 24, 25, juce::Justification::centredLeft);
        ly += 29;
    }
    g.setColour (line);
    g.drawHorizontalLine (ly + 4, (float) left.getX() + 10, (float) left.getRight() - 10);
    g.setColour (juce::Colours::white);
    g.setFont (11.0f);
    g.drawText (currentFile.existsAsFile() ? currentFile.getFileName() : "No audio imported",
                left.getX() + 12, ly + 17, left.getWidth() - 24, 42, juce::Justification::topLeft);

    // Timeline ruler and lanes
    auto ruler = timeline.withHeight (42).reduced (8, 0);
    g.setColour (muted);
    g.setFont (10.0f);
    for (int i = 0; i < 12; ++i)
    {
        int x = ruler.getX() + i * ruler.getWidth() / 12;
        g.drawVerticalLine (x, (float) ruler.getY(), (float) timeline.getBottom() - 8.0f);
        g.drawText (juce::String (i * 4 + 1), x + 3, ruler.getY() + 4, 30, 15, juce::Justification::left);
    }
    auto lanes = timeline.withTrimmedTop (42).withTrimmedBottom (8);
    const juce::String names[] { "VOCAL LEAD", "DOUBLES", "ADLIBS", "INSTRUMENTAL", "VOCAL BUS" };
    const juce::Colour colours[] { magenta, purple, blue, cyan, juce::Colour (0xff55b68a) };
    int laneHeight = juce::jmax (54, lanes.getHeight() / 5);
    for (int i = 0; i < 5; ++i)
        drawTrackLane (g, lanes.removeFromTop (laneHeight), names[i], colours[i], i);

    // Mixer
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("MIXER", bottom.getX() + 12, bottom.getY() + 8, 100, 22, juce::Justification::centredLeft);
    auto channels = bottom.reduced (8).withTrimmedTop (34);
    const juce::String channelNames[] { "LEAD", "DOUBLES", "ADLIBS", "BEAT", "VOX BUS", "FX BUS", "MASTER" };
    const juce::Colour channelColours[] { magenta, purple, blue, cyan, juce::Colour (0xff55b68a), purple, cyan };
    int cw = channels.getWidth() / 7;
    for (int i = 0; i < 7; ++i)
        drawMixerChannel (g, { channels.getX() + i * cw + 3, channels.getY(), cw - 6, channels.getHeight() },
                          channelNames[i], channelColours[i], 0.72f - i * 0.035f);

    // Inspector
    g.setColour (cyan);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("INSPECTOR", right.getX() + 12, right.getY() + 10, right.getWidth() - 24, 24);
    const juce::String effects[] { "PARAMETRIC EQ", "COMPRESSOR", "DE-ESSER", "SATURATION", "REVERB", "DELAY", "STEREO IMAGE" };
    int ey = right.getY() + 48;
    for (auto effect : effects)
    {
        auto card = juce::Rectangle<int> (right.getX() + 9, ey, right.getWidth() - 18, 66);
        g.setColour (panel2);
        g.fillRoundedRectangle (card.toFloat(), 4.0f);
        g.setColour (line);
        g.drawRoundedRectangle (card.toFloat(), 4.0f, 1.0f);
        g.setColour (juce::Colours::white);
        g.setFont (10.0f);
        g.drawText (effect, card.reduced (9).removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (cyan.withAlpha (0.8f));
        juce::Path curve;
        curve.startNewSubPath ((float) card.getX() + 12, (float) card.getBottom() - 13);
        curve.cubicTo ((float) card.getCentreX(), (float) card.getY() + 20,
                       (float) card.getCentreX(), (float) card.getY() + 20,
                       (float) card.getRight() - 12, (float) card.getY() + 28);
        g.strokePath (curve, juce::PathStrokeType (1.5f));
        ey += 73;
        if (ey + 66 > right.getBottom()) break;
    }
}

void MainComponent::resized()
{
    auto header = getLocalBounds().removeFromTop (62);
    header.removeFromLeft (220);
    importButton.setBounds (header.removeFromLeft (125).reduced (4, 13));
    playButton.setBounds (header.removeFromLeft (70).reduced (3, 13));
    stopButton.setBounds (header.removeFromLeft (70).reduced (3, 13));
    recordButton.setBounds (header.removeFromLeft (75).reduced (3, 13));
    timeLabel.setBounds (header.removeFromRight (250).reduced (8, 13));
    statusLabel.setBounds (header.reduced (10, 13));
}
