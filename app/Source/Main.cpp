#include <juce_gui_extra/juce_gui_extra.h>

#include "MainComponent.h"

class TremoloopApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override
    {
        // упали — пишем, где: ~/Library/Application Support/TREMOLOOP/crash.log
        juce::SystemStats::setApplicationCrashHandler ([] (void*)
        {
            const auto log = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                 .getChildFile ("Application Support").getChildFile ("TREMOLOOP").getChildFile ("crash.log");
            log.appendText (juce::Time::getCurrentTime().toString (true, true) + "\n" + juce::SystemStats::getStackBacktrace() + "\n");
        });
        window = std::make_unique<Window> (getApplicationName());
    }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted (const juce::String&) override {}

private:
    class Window final : public juce::DocumentWindow
    {
    public:
        explicit Window (const juce::String& name)
            : DocumentWindow (name, juce::Colour (0xff120e18), DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new tl::MainComponent(), true);
            setResizable (true, true);
            setResizeLimits (1100, 700, 4000, 3000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Window)
    };

    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (TremoloopApplication)
