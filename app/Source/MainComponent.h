// Generador LTC — ventana principal
#pragma once
#include <JuceHeader.h>
#include "Engine.h"
#include "SetPage.h"
#include "Widgets.h"

namespace ltcapp
{
struct MidiOutSink : MidiSink
{
    explicit MidiOutSink (MidiOut& o) : out (o) {}
    void push (const uint8_t* d, int len, uint64_t ns) override { out.push (d, len, ns); }
    void newGeneration() override { out.newGeneration(); }
    MidiOut& out;
};

class MtcPage : public juce::Component, private juce::ChangeListener
{
public:
    MtcPage (Engine&, juce::AudioDeviceManager&, juce::PropertiesFile&);
    ~MtcPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                      // llamado por el timer de la ventana
    void refreshChannels();
    int heightFor (int width);

private:
    int layout (int width, bool apply);
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refreshChannels(); }
    void setMode (int m);
    void showMode();
    void applyGenStart();
    void save();

    Engine& engine; juce::AudioDeviceManager& dm; juce::PropertiesFile& props;

    juce::TextButton modeLtc { "LTC POR AUDIO" }, modeGen { "GENERADOR" };
    juce::ComboBox inCh, gRate, mtcRate, fw;
    Meter inMeter;
    juce::TextEditor gH, gM, gS, gF;
    juce::TextButton play { "PLAY" }, pause { "PAUSA" }, stop { "STOP" }, ff { "ENVIAR FULL FRAME" };
    juce::Slider offset;
    juce::Label stats, guide, setNote;

    std::array<juce::Rectangle<int>, 3> cols;
    int shownMode = -1;
    bool ready = false;
};

class FilesPage : public juce::Component, private juce::Thread
{
public:
    explicit FilesPage (juce::PropertiesFile&);
    ~FilesPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    int heightFor (int width) { return layout (width, false); }

private:
    int layout (int width, bool apply);
    void run() override;
    void start();
    juce::PropertiesFile& props;
    juce::TextEditor offH, offM, offS, offF, durH, durM, durS, numFiles, intH, intM;
    juce::ComboBox fps, sync, bits, srate;
    juce::TextButton gen { "GENERAR ARCHIVOS" };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File outDir;
    std::array<juce::Rectangle<int>, 3> cols;
};

class MainComponent : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void showPage (int p);               // 0 LTC > MTC, 1 Generador de Archivos, 2 Set list
    void setDark (bool);
    Engine& getEngine() { return engine; }
    juce::PropertiesFile& getProps() { return *appProps.getUserSettings(); }

private:
    void timerCallback() override;
    juce::PropertiesFile& initProps();

    Look look;
    juce::ApplicationProperties appProps;
    juce::AudioDeviceManager dm;
    MidiOut midiOut;
    MidiOutSink sink { midiOut };
    Engine engine { sink };
    MtcPage mtc;
    FilesPage files;
    SetPage set;
    ClockView clock { engine };
    OutputBar outputs;
    juce::TextButton tabs[3] { juce::TextButton ("LTC > MTC"), juce::TextButton ("Generador de Archivos"), juce::TextButton ("Set list") };
    juce::TextButton theme;
    juce::Viewport mtcView, filesView;   // si la ventana es baja, estas páginas se desplazan
    juce::TooltipWindow tips { this };
    int headH = 64, footH = 36, margin = 32;
    juce::Image logoLight, logoDark;
    int page = 0;
};

// Ajusta la escala al tamaño de la ventana: en ventanas grandes todo crece, en las muy pequeñas encoge un poco.
// La recolocación la hace cada página. Sólo cambia el dibujo: el audio y el MIDI van en sus propios hilos.
class ScaledContent : public juce::Component
{
public:
    ScaledContent() { addAndMakeVisible (main); setSize (main.getWidth(), main.getHeight()); }
    void resized() override;
    static float scaleFor (int w, int h);
    MainComponent main;
};
} // namespace ltcapp
