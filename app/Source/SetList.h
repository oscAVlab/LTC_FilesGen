// Generador LTC — set list y presets (sin interfaz)
#pragma once
#include <JuceHeader.h>
#include "Engine.h"
#include <vector>

namespace ltcapp
{
struct Song
{
    int uid = 0;                 // identificador en esta sesión (para el motor)
    juce::String id, name;
    tc::Label start;
    int seconds = 0;             // duración (0 = sin final)
    bool chain = false;          // al terminar: false = parar, true = lanzar el siguiente
    juce::var raw;               // lo leído del archivo, para conservar claves desconocidas

    static Song create();
};

struct SetList
{
    int rate = tc::R25;          // un solo frame rate para todo el set
    std::vector<Song> songs;

    void setRate (int newRate);                    // ajusta los frames que no existan en el rate nuevo
    std::vector<Cue> cues() const;
    tc::Label suggestedStart() const;              // siguiente hora en punto libre
    int overlapOf (int index) const;               // índice del tema con el que se pisa, o -1
    int indexOfUid (int uid) const;
};

tc::Label validLabel (tc::Label l, int rateId);

// Preset osc[AV]lab v1: un archivo JSON por preset, con lo propio de la app dentro de "datos".
struct Preset
{
    juce::String id, name;
    int rev = 0;                 // 0 = todavía sin guardar
    SetList set;
    juce::var raw;

    static Preset createNew();
    juce::var toVar() const;
    juce::String contentKey() const;               // para saber si hay cambios sin guardar
    static bool fromText (const juce::String& json, Preset& out, juce::String& error);
};

class PresetLibrary
{
public:
    explicit PresetLibrary (juce::File folder) : dir (std::move (folder)) {}
    static juce::File defaultFolder();

    struct Entry { juce::File file; juce::String id, name, error; };
    std::vector<Entry> scan() const;                                      // por nombre; los ilegibles llevan error
    bool save (Preset& p, juce::String& error) const;                     // sube rev y fecha
    bool saveAsNew (Preset& p, const juce::String& name, juce::String& error) const;
    bool importFile (const juce::File& f, Preset& out, juce::String& error) const;
    static bool load (const juce::File& f, Preset& out, juce::String& error);
    static bool write (const juce::File& f, const Preset& p);

private:
    juce::File fileFor (const juce::String& id) const { return dir.getChildFile (id + ".oscpreset"); }
    juce::File dir;
};
} // namespace ltcapp
