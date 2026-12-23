// Generador LTC — lector/generador LTC → MTC regenerado
#include "MainComponent.h"

class LtcApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String&) override { window = std::make_unique<Window>(); }
    void shutdown() override                        { window.reset(); }
    void systemRequestedQuit() override             { quit(); }

private:
    struct Window : juce::DocumentWindow
    {
        Window() : DocumentWindow ("Generador LTC", juce::Colour (0xff0d0d0c), allButtons)
        {
            setUsingNativeTitleBar (true);
            auto* c = new ltcapp::ScaledContent();
            props = &c->main.getProps();
            setContentOwned (c, true);
            setResizable (true, false);
            setResizeLimits (390, 450, 10000, 10000);
            centreWithSize (getWidth(), getHeight());
            const auto saved = props->getValue ("window");      // vuelve al tamaño y sitio de la última vez
            if (saved.isNotEmpty()) restoreWindowStateFromString (saved);
            setVisible (true);
        }
        ~Window() override { props->setValue ("window", getWindowStateAsString()); }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
        juce::PropertiesFile* props = nullptr;
    };
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (LtcApp)
