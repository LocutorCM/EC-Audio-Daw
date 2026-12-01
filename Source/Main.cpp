#include <JuceHeader.h>
#include "VisualReferenceComponent.h"

class ECAudioDawApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "EC Audio Daw · Visual Preview"; }
    const juce::String getApplicationVersion() override { return "29.1-preview"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        mainWindow = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { mainWindow.reset(); }

    class MainWindow final : public juce::DocumentWindow
    {
    public:
        explicit MainWindow (const juce::String& name)
            : DocumentWindow (name, juce::Colour (0xff101216), allButtons)
        {
            setUsingNativeTitleBar (false);
            setTitleBarHeight (0);
            setContentOwned (new VisualReferenceComponent(), true);
            setResizable (true, true);
            centreWithSize (1440, 900);
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (ECAudioDawApplication)
