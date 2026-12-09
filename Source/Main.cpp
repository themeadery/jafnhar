/*
  ==============================================================================

    This file contains the basic startup code for a JUCE application.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MainComponent.h"
#include "Logger.h"

//==============================================================================
class jafnharApplication  : public juce::JUCEApplication
{
public:
    //==============================================================================
    jafnharApplication() {}

    const juce::String getApplicationName() override       { return ProjectInfo::projectName; }
    const juce::String getApplicationVersion() override    { return ProjectInfo::versionString; }
    bool moreThanOneInstanceAllowed() override             { return true; }

    //==============================================================================
    void initialise (const juce::String& /*commandLine*/) override
    {
        // This method is where you should put your application's initialisation code..

        mainWindow.reset (new MainWindow (getApplicationName()));
    }

    void shutdown() override
    {
        // Add your application's shutdown code here..

        mainWindow = nullptr; // (deletes our window)
    }

    //==============================================================================
    void systemRequestedQuit() override
    {
        // This is called when the app is being asked to quit: you can ignore this
        // request and let the app carry on running, or call quit() to allow the app to close.
        quit();
    }

    void anotherInstanceStarted (const juce::String& /*commandLine*/) override
    {
        // When another instance of the app is launched while this one is running,
        // this method is invoked, and the commandLine parameter tells you what
        // the other instance's command-line arguments were.
    }

    //==============================================================================
    /*
        This class implements the desktop window that contains an instance of
        our MainComponent class.
    */
    class MainWindow    : public juce::DocumentWindow
    {
    public:
        MainWindow (juce::String name)
            : DocumentWindow (name,
                              juce::Desktop::getInstance().getDefaultLookAndFeel()
                                                          .findColour (juce::ResizableWindow::backgroundColourId),
                              DocumentWindow::allButtons)
        {
            setTitleBarHeight (0);

            auto* mc = new MainComponent();
            setContentOwned (mc, true);

           #if JUCE_IOS || JUCE_ANDROID
            setFullScreen (true);
           #else
            setResizable (false, false);
            const int targetW = mc->getWidth();
            const int targetH = mc->getHeight();
            const auto savedState = mc->getSavedWindowState();

            if (savedState.isNotEmpty() && restoreWindowStateFromString (savedState))
            {
                setSize (targetW, targetH);
                spdlog::info ("Restored window state: '{}' (sized to {}x{})",
                              savedState.toStdString(), targetW, targetH);
            }
            else
            {
                centreWithSize (targetW, targetH);
            }
           #endif

            setVisible (true);
        }

        ~MainWindow() override
        {
            if (auto* mc = dynamic_cast<MainComponent*> (getContentComponent()))
                mc->saveWindowState (getWindowStateAsString());
        }

        juce::BorderSize<int> getContentComponentBorder() const override
        {
            return juce::BorderSize<int>(0);
        }

        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (jafnharApplication)
