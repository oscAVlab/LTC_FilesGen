// Generador LTC — página Set list
#pragma once
#include "SetList.h"
#include "Widgets.h"

namespace ltcapp
{
class SetPage : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    SetPage (Engine&, juce::File presetFolder, juce::File workingFile);
    ~SetPage() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                                  // timer de la ventana
    bool handleKey (const juce::KeyPress&);          // Intro, espacio, flechas
    juce::String activeSongName() const { return activeName; }

private:
    class Row;
    // ---- set ----
    void rebuildRows();
    void layoutPresets (juce::Rectangle<int>);
    void changed();                                  // algo del set ha cambiado: motor, avisos y copia de trabajo
    void pushUndo();
    void undo();
    Song* beginEdit (int uid, int column);
    void addSong();
    void removeSong (int uid);
    void moveSong (int uid, int targetIndex);
    void select (int uid);
    void launch (int uid);
    void launchSelected();
    void togglePause();
    Song* songFor (int uid);
    // ---- presets ----
    bool isDirty() const { return current.contentKey() != savedKey; }
    void openPreset (Preset p, bool saved);
    void ifSafeToLeave (std::function<void()>);      // pregunta si hay cambios sin guardar
    bool savePreset();
    void savePresetAs (std::function<void()> then = {});
    void deletePreset();
    void importPreset();
    void exportPreset();
    void rescan();
    void showMessage (const juce::String&);
    void writeWorking();
    void timerCallback() override { stopTimer(); writeWorking(); }

    int getNumRows() override { return (int) entries.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;

    Engine& engine;
    PresetLibrary library;
    juce::File working;
    Preset current;
    juce::String savedKey, activeName;
    std::vector<PresetLibrary::Entry> entries;
    std::vector<SetList> history;
    int selectedUid = -1, lastLaunch = 0, lastActive = -1, dragUid = -1, editKey = -1;
    std::vector<int> overlaps;                       // por fila: con qué tema se pisa, o -1
    juce::String overlapText;
    juce::uint32 lastKeyLaunch = 0, lastKeySpace = 0;
    bool wasDirty = false;

    juce::TextEditor setName;
    juce::ComboBox rate;
    juce::TextButton add { U ("AÑADIR TEMA") }, undoBtn { "DESHACER" };
    juce::TextButton go { "LANZAR" }, pause { "PAUSA" }, stop { "STOP" };
    juce::TextButton presetsBtn { "PRESETS" };       // sólo en ventanas estrechas: cambia temas por presets
    juce::Viewport view;
    juce::Component rowsHolder;
    std::vector<std::unique_ptr<Row>> rows;
    juce::Label message;

    juce::ListBox list { "Presets", this };
    juce::TextButton save { "GUARDAR" }, saveAs { "GUARDAR COMO" }, fresh { "NUEVO" }, del { "BORRAR" }, imp { "IMPORTAR" }, exp { "EXPORTAR" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> header, side;
    bool compact = false, twoLines = false, showPresets = false;
    int rowH = 46;
};
} // namespace ltcapp
