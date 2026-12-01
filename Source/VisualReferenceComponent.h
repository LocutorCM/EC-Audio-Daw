#pragma once
#include <JuceHeader.h>

class VisualReferenceComponent final : public juce::Component
{
public:
    VisualReferenceComponent();
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    enum class Screen { project, trackType, daw };
    enum class Overlay { none, mixer, settings };
    void drawTopBar(juce::Graphics&, int, int, const juce::String&);
    void drawProjectScreen(juce::Graphics&, int, int);
    void drawTrackTypeScreen(juce::Graphics&, int, int);
    void drawDawScreen(juce::Graphics&, int, int);
    void drawMixer(juce::Graphics&, int, int);
    void drawSettings(juce::Graphics&, int, int);
    void text(juce::Graphics&, const juce::String&, juce::Rectangle<int>, int, juce::Colour, bool = false, juce::Justification = juce::Justification::centredLeft);
    void button(juce::Graphics&, juce::Rectangle<int>, const juce::String&, juce::Colour, bool = false);
    void card(juce::Graphics&, juce::Rectangle<int>, const juce::String&, const juce::String&, const juce::String&, juce::Colour, bool);
    void panel(juce::Graphics&, juce::Rectangle<int>, juce::Colour = juce::Colour(0xff1f1f1f));
    Screen screen = Screen::project;
    Overlay overlay = Overlay::none;
    int selectedTemplate = 0;
    int selectedTrackType = 0;
    int projectTab = 0;
    int settingsTab = 1;
    int settingsSection = 0;
    int trackCount = 1;
    bool mixerVisible = false;
    bool showHelp = false;
    juce::String projectName = "Mi Canción 1";
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VisualReferenceComponent)
};
