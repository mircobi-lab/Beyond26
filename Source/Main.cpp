#include "ui/MainComponent.h"
#include "ui/MBStudioLookAndFeel.h"

#include <juce_gui_extra/juce_gui_extra.h>

namespace beyond26
{
class Application final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Beyond26"; }
    const juce::String getApplicationVersion() override  { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override           { return false; }

    void initialise (const juce::String&) override
    {
        juce::LookAndFeel::setDefaultLookAndFeel (&hardwareLook);
        window = std::make_unique<Window>();
    }

    void shutdown() override
    {
        window = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void systemRequestedQuit() override { quit(); }

private:
    class Window final : public juce::DocumentWindow
    {
    public:
        Window() : juce::DocumentWindow ("Beyond26",
                                         juce::Colour (0xff101112),
                                         juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent(), true);
            setResizable (true, false);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

    MBStudioLookAndFeel hardwareLook;
    std::unique_ptr<Window> window;
};
} // namespace beyond26

START_JUCE_APPLICATION (beyond26::Application)
