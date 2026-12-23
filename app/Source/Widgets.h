// Generador LTC — piezas de interfaz compartidas por las páginas
#pragma once
#include <JuceHeader.h>
#include "Engine.h"
#include "Look.h"

namespace ltcapp
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
juce::Font mono (float size);
juce::Font sans (float size, bool bold = false);
void heading (juce::Graphics&, juce::Rectangle<int> col, const juce::String&);
void caption (juce::Graphics&, juce::Rectangle<int> r, const juce::String&);
void captionAbove (juce::Graphics&, const juce::Component&, const juce::String&);
void styleEditor (juce::TextEditor&, const juce::String& value);
inline int intOf (const juce::TextEditor& e) { return e.getText().getIntValue(); }

// Etiquetas con color de tema: se vuelven a pintar al cambiar entre paper y dark.
enum class Tint { Text, Dim };
void setTint (juce::Label&, Tint);
void restyleTree (juce::Component&);

// Devuelve el teclado a la ventana (atajos) al terminar de escribir
void releaseKeyboard (juce::Component& from);

// Reparte bloques en 3, 2 o 1 columnas según el ancho. heights = alto que necesita cada bloque. Devuelve el alto total.
int flowColumns (juce::Rectangle<int> area, const std::array<int, 3>& heights, std::array<juce::Rectangle<int>, 3>& out);

// Diálogos propios (no paran el audio). La respuesta es el índice del botón; Escape = el último.
void ask (const juce::String& title, const juce::String& message, const juce::StringArray& buttons, std::function<void (int)>);
void askText (const juce::String& title, const juce::String& value, const juce::String& okLabel, std::function<void (juce::String)>);

class Meter : public juce::Component
{
public:
    void setLevel (float l) { if (std::abs (l - level) > 0.001f) { level = l; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    float level = 0;
};

// Botón con un dibujo en vez de texto
class IconButton : public juce::Button
{
public:
    enum Icon { Play, Remove };
    IconButton (Icon i, const juce::String& name) : juce::Button (name), icon (i) { setTitle (name); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    Icon icon;
};

// HH:MM:SS(:FF) en casillas de dos cifras; al completar una pasa a la siguiente
class TimeBoxes : public juce::Component
{
public:
    explicit TimeBoxes (int numBoxes);
    void setValues (std::array<int, 4> v);
    std::array<int, 4> getValues() const;
    void setWarning (bool);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onChange;         // mientras se escribe
    std::function<void()> onDone;           // al salir de una casilla
private:
    int num;
    bool warning = false, setting = false;
    std::array<juce::TextEditor, 4> box;
};

// Reloj grande, estado y tema en curso. Común a LTC > MTC y Set list.
class ClockView : public juce::Component
{
public:
    explicit ClockView (Engine& e) : engine (e) {}
    void refresh();
    void setSongName (const juce::String& n) { if (n != song) { song = n; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    Engine& engine;
    juce::String song, tcText { "00:00:00:00" }, stateText, rateText, infoText, leftText;
    double progress = -1;
    bool stateOk = false;
};

// Por dónde sale todo: interfaz de audio, puerto MTC y LTC por audio. Común a LTC > MTC y Set list.
class OutputBar : public juce::Component, private juce::ChangeListener
{
public:
    OutputBar (Engine&, MidiOut&, juce::AudioDeviceManager&, juce::PropertiesFile&);
    ~OutputBar() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void refreshChannels();
    void refreshDestinations();
    void setCollapsible (bool);              // en ventanas pequeñas se pliega en una línea
    bool isOpen() const { return ! collapsible || open; }
    int heightFor (int width);
    std::function<void()> onToggle;
    static void fillChannels (juce::ComboBox&, const juce::StringArray& names, const juce::BigInteger& active, int selected);
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refreshChannels(); }
    int layout (int width, bool apply);
    Engine& engine; MidiOut& midi; juce::AudioDeviceManager& dm; juce::PropertiesFile& props;
    bool collapsible = false, open = false;
    juce::TextButton toggle { "SALIDAS" };
    juce::String summary;
    juce::TextButton audioBtn { U ("INTERFAZ DE AUDIO…") }, refreshBtn { "ACTUALIZAR" };
    juce::ComboBox dest, outCh;
    juce::ToggleButton ltcOut { "Sacar LTC por audio" };
    Meter outMeter;
};
} // namespace ltcapp
