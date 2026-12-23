// Generador LTC — página Set list
#include "SetPage.h"

namespace ltcapp
{
using namespace colours;

// Columnas comunes a la cabecera y a las filas
struct Cols
{
    juce::Rectangle<int> num, play, name, start, dur, end, del;
    Cols (juce::Rectangle<int> r, bool twoLines)
    {
        if (twoLines)       // ventana estrecha: arriba el nombre, debajo los tiempos con su rótulo
        {
            auto top = r.removeFromTop (44);
            num = top.removeFromLeft (36);
            play = top.removeFromLeft (44); top.removeFromLeft (8);
            del = top.removeFromRight (34); top.removeFromRight (2);
            name = top;
            auto low = r.withTrimmedTop (18).withHeight (36).withTrimmedLeft (8);
            start = low.removeFromLeft (162); low.removeFromLeft (12);
            dur = low.removeFromLeft (118); low.removeFromLeft (12);
            end = low.removeFromLeft (142);
            return;
        }
        num = r.removeFromLeft (44);
        play = r.removeFromLeft (44); r.removeFromLeft (12);
        del = r.removeFromRight (36); r.removeFromRight (4);
        end = r.removeFromRight (142); r.removeFromRight (16);
        dur = r.removeFromRight (118); r.removeFromRight (16);
        start = r.removeFromRight (162); r.removeFromRight (16);
        name = r;
    }
};

// =====================================================================  Fila
class SetPage::Row : public juce::Component
{
public:
    Row (SetPage& p, const Song& s) : uid (s.uid), page (p)
    {
        for (juce::Component* c : { (juce::Component*) &play, (juce::Component*) &name, (juce::Component*) &start, (juce::Component*) &dur,
                                    (juce::Component*) &end, (juce::Component*) &del }) addAndMakeVisible (c);
        for (juce::Component* c : { (juce::Component*) &play, (juce::Component*) &end, (juce::Component*) &del }) c->setWantsKeyboardFocus (false);
        play.onClick = [this] { page.launch (uid); };
        del.onClick = [this]      // fuera del clic: la fila se borra a sí misma
        {
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<SetPage> (&page), u = uid] { if (safe != nullptr) safe->removeSong (u); });
        };

        name.setInputRestrictions (80);
        name.setFont (sans (16.0f));
        name.setText (s.name, false);
        name.setTextToShowWhenEmpty ("Nombre del tema", dim);
        name.setIndents (8, 6);
        name.onTextChange = [this] { if (auto* x = page.beginEdit (uid, 0)) { x->name = name.getText(); page.changed(); } };
        name.onReturnKey = name.onEscapeKey = [this] { releaseKeyboard (*this); };

        start.setValues ({ s.start.h, s.start.m, s.start.s, s.start.f });
        start.onChange = [this]
        {
            if (auto* x = page.beginEdit (uid, 1)) { const auto v = start.getValues(); x->start = validLabel ({ v[0], v[1], v[2], v[3] }, page.current.set.rate); page.changed(); }
        };
        start.onDone = [this] { showStart(); };
        dur.setValues ({ s.seconds / 3600, (s.seconds / 60) % 60, s.seconds % 60, 0 });
        dur.onChange = [this]
        {
            if (auto* x = page.beginEdit (uid, 2))
            {
                const auto v = dur.getValues();
                x->seconds = juce::jmin (23, v[0]) * 3600 + juce::jmin (59, v[1]) * 60 + juce::jmin (59, v[2]);
                page.changed();
            }
        };
        dur.onDone = [this] { if (auto* x = page.songFor (uid)) dur.setValues ({ x->seconds / 3600, (x->seconds / 60) % 60, x->seconds % 60, 0 }); };
        end.addItem ("Parar", 1); end.addItem ("Lanzar siguiente", 2);
        end.setSelectedId (s.chain ? 2 : 1, juce::dontSendNotification);
        end.onChange = [this] { if (auto* x = page.beginEdit (uid, 3)) { x->chain = end.getSelectedId() == 2; page.changed(); } };
        play.setTooltip ("Lanzar este tema ahora");
        del.setTooltip ("Quitar el tema (se puede deshacer)");
    }

    void showStart() { if (auto* x = page.songFor (uid)) start.setValues ({ x->start.h, x->start.m, x->start.s, x->start.f }); }

    void update (int newIndex, bool sel, bool act, bool overlaps)
    {
        const bool hasEnd = page.songFor (uid) != nullptr && page.songFor (uid)->seconds > 0;
        end.setEnabled (hasEnd);                  // sin duración no hay final que atender
        end.setAlpha (hasEnd ? 1.0f : 0.4f);
        start.setWarning (overlaps);
        play.setToggleState (act, juce::dontSendNotification);
        if (index != newIndex || selected != sel || active != act) { index = newIndex; selected = sel; active = act; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().withTrimmedBottom (1);
        if (active) { g.setColour (accent.withAlpha (dark ? 0.20f : 0.24f)); g.fillRect (r); }
        if (selected)
        {
            g.setColour (accentText);
            g.drawRect (r, 1);
            g.fillRect (r.withWidth (4));
        }
        g.setColour (line);
        g.fillRect (0, getHeight() - 1, getWidth(), 1);
        g.setColour (selected ? accentText : dim);
        g.setFont (mono (15.0f));
        g.drawText (juce::String (index + 1), Cols (getLocalBounds(), page.twoLines).num, juce::Justification::centred);
        if (page.twoLines)
        {
            captionAbove (g, start, "Inicio  H : M : S : F");
            captionAbove (g, dur, U ("Duración  H : M : S"));
            captionAbove (g, end, "Al terminar");
        }
    }
    void resized() override
    {
        const Cols c (getLocalBounds().withTrimmedBottom (1), page.twoLines);
        play.setBounds (c.play.withSizeKeepingCentre (40, 32));
        name.setBounds (c.name.withSizeKeepingCentre (c.name.getWidth(), 32));
        start.setBounds (c.start.withSizeKeepingCentre (c.start.getWidth(), 33).translated (0, 1));
        dur.setBounds (c.dur.withSizeKeepingCentre (c.dur.getWidth(), 33).translated (0, 1));
        end.setBounds (c.end.withSizeKeepingCentre (c.end.getWidth(), 30));
        del.setBounds (c.del.withSizeKeepingCentre (30, 30));
    }
    // clic = elegir; arrastrar = cambiar el orden
    void mouseDown (const juce::MouseEvent&) override { page.select (uid); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() < 6) return;
        const int target = e.getEventRelativeTo (&page.rowsHolder).y / page.rowH;
        page.moveSong (uid, target);
    }
    void mouseUp (const juce::MouseEvent&) override { page.dragUid = -1; }

    const int uid;
private:
    SetPage& page;
    int index = -1; bool selected = false, active = false;
    IconButton play { IconButton::Play, "Lanzar" }, del { IconButton::Remove, "Quitar" };
    juce::TextEditor name;
    TimeBoxes start { 4 }, dur { 3 };
    juce::ComboBox end;
};

// =====================================================================  Página
SetPage::SetPage (Engine& e, juce::File presetFolder, juce::File workingFile)
    : engine (e), library (std::move (presetFolder)), working (std::move (workingFile))
{
    for (juce::Component* c : { (juce::Component*) &setName, (juce::Component*) &rate, (juce::Component*) &add, (juce::Component*) &undoBtn, (juce::Component*) &go,
                                (juce::Component*) &pause, (juce::Component*) &stop, (juce::Component*) &presetsBtn, (juce::Component*) &view, (juce::Component*) &message, (juce::Component*) &list,
                                (juce::Component*) &save, (juce::Component*) &saveAs, (juce::Component*) &fresh, (juce::Component*) &del, (juce::Component*) &imp,
                                (juce::Component*) &exp })
    {
        addAndMakeVisible (c);
        if (c != &setName) c->setWantsKeyboardFocus (false);
    }
    view.setViewedComponent (&rowsHolder, false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (10);

    setName.setFont (sans (20.0f, true));
    setName.setInputRestrictions (80);
    setName.setTextToShowWhenEmpty ("Nombre del set", dim);
    setName.setIndents (8, 6);
    setName.onTextChange = [this] { current.name = setName.getText(); changed(); };
    setName.onReturnKey = setName.onEscapeKey = [this] { releaseKeyboard (setName); };

    for (int i = 0; i < tc::NumRates; ++i) rate.addItem (juce::String (tc::rate (i).label) + " fps", i + 1);
    rate.onChange = [this]
    {
        pushUndo();
        current.set.setRate (rate.getSelectedId() - 1);
        for (auto& r : rows) r->showStart();
        changed();
    };
    add.onClick = [this] { addSong(); };
    undoBtn.onClick = [this] { undo(); };
    go.onClick = [this] { launchSelected(); };
    go.setColour (juce::TextButton::buttonColourId, accent);
    go.setColour (juce::TextButton::textColourOffId, ink);
    pause.onClick = [this] { togglePause(); };
    stop.onClick = [this] { if (engine.mode.load() == 2) engine.stop(); };

    presetsBtn.onClick = [this] { showPresets = ! showPresets; resized(); repaint(); };
    list.setRowHeight (32);
    list.setOutlineThickness (1);
    save.onClick = [this] { savePreset(); };
    saveAs.onClick = [this] { savePresetAs(); };
    fresh.onClick = [this] { ifSafeToLeave ([this] { openPreset (Preset::createNew(), true); }); };
    del.onClick = [this] { deletePreset(); };
    imp.onClick = [this] { ifSafeToLeave ([this] { importPreset(); }); };
    exp.onClick = [this] { exportPreset(); };

    message.setFont (sans (13.0f));
    setTint (message, Tint::Dim);

    // vuelve tal y como se dejó, guardado o no
    rescan();
    Preset p; juce::String err;
    if (working.existsAsFile() && PresetLibrary::load (working, p, err))
    {
        openPreset (p, false);
        savedKey = {};
        for (auto& en : entries)
        {
            Preset onDisk;
            if (en.id == p.id && PresetLibrary::load (en.file, onDisk, err)) savedKey = onDisk.contentKey();
        }
    }
    else openPreset (Preset::createNew(), true);
}

SetPage::~SetPage() { if (isTimerRunning()) writeWorking(); }

Song* SetPage::songFor (int uid)
{
    const int i = current.set.indexOfUid (uid);
    return i >= 0 ? &current.set.songs[(size_t) i] : nullptr;
}

void SetPage::rebuildRows()
{
    rows.clear();
    for (auto& s : current.set.songs)
    {
        rows.push_back (std::make_unique<Row> (*this, s));
        rowsHolder.addAndMakeVisible (*rows.back());
    }
    resized();
}

void SetPage::changed()
{
    engine.setCues (current.set.cues());
    overlaps.clear();
    for (int i = 0; i < (int) current.set.songs.size(); ++i) overlaps.push_back (current.set.overlapOf (i));
    if (auto* s = songFor (lastActive)) activeName = s->name;
    startTimer (800);
    refresh();
    repaint();
}

void SetPage::writeWorking() { if (! PresetLibrary::write (working, current)) showMessage ("No se pudo guardar la copia de trabajo."); }
void SetPage::showMessage (const juce::String& t) { message.setText (t, juce::dontSendNotification); }

// Un paso de deshacer por campo editado, no por cada tecla
Song* SetPage::beginEdit (int uid, int column)
{
    const int key = uid * 4 + column;
    if (key != editKey) { pushUndo(); editKey = key; }
    return songFor (uid);
}

void SetPage::pushUndo()
{
    editKey = -1;
    history.push_back (current.set);
    if (history.size() > 50) history.erase (history.begin());
}
void SetPage::undo()
{
    if (history.empty()) return;
    editKey = -1;
    current.set = history.back();
    history.pop_back();
    rate.setSelectedId (current.set.rate + 1, juce::dontSendNotification);
    rebuildRows();
    changed();
}

void SetPage::addSong()
{
    if ((int) current.set.songs.size() >= Engine::maxCues) { showMessage (U ("Un set admite 256 temas como máximo.")); return; }
    pushUndo();
    auto s = Song::create();
    s.name = "Tema " + juce::String (current.set.songs.size() + 1);
    s.start = current.set.suggestedStart();
    current.set.songs.push_back (s);
    if (selectedUid < 0 && ! engine.running.load()) selectedUid = s.uid;
    rebuildRows();
    changed();
    view.setViewPositionProportionately (0.0, 1.0);
}

void SetPage::removeSong (int uid)
{
    const int i = current.set.indexOfUid (uid);
    if (i < 0) return;
    pushUndo();
    auto& v = current.set.songs;
    v.erase (v.begin() + i);
    if (selectedUid == uid) selectedUid = i < (int) v.size() ? v[(size_t) i].uid : -1;
    rebuildRows();
    changed();
}

void SetPage::moveSong (int uid, int target)
{
    auto& v = current.set.songs;
    const int i = current.set.indexOfUid (uid);
    target = juce::jlimit (0, (int) v.size() - 1, target);
    if (i < 0 || target == i) return;
    if (dragUid != uid) { pushUndo(); dragUid = uid; }      // un solo paso de deshacer por arrastre
    auto s = v[(size_t) i];
    v.erase (v.begin() + i);
    v.insert (v.begin() + target, s);
    auto r = std::move (rows[(size_t) i]);
    rows.erase (rows.begin() + i);
    rows.insert (rows.begin() + target, std::move (r));
    resized();
    changed();
}

void SetPage::select (int uid) { selectedUid = uid; refresh(); }

void SetPage::launch (int uid)
{
    // un nombre a medio escribir no debe quedarse con el teclado cuando empieza el tema
    if (isShowing()) releaseKeyboard (*this);
    engine.launch (uid);
}

void SetPage::launchSelected() { if (songFor (selectedUid) != nullptr) launch (selectedUid); }

void SetPage::togglePause()
{
    if (engine.mode.load() != 2) return;
    if (engine.running.load()) engine.pause();
    else if (engine.state.load() == (int) State::Pausa || engine.state.load() == (int) State::Parado) engine.play();
}

bool SetPage::handleKey (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::returnKey)
    {
        const auto t = juce::Time::getMillisecondCounter();     // Intro mantenido no debe recorrer el set entero
        const bool repeat = t - lastKeyLaunch < 600;
        lastKeyLaunch = t;
        if (! repeat) launchSelected();
        return true;
    }
    if (k == juce::KeyPress::spaceKey)
    {
        const auto t = juce::Time::getMillisecondCounter();
        const bool repeat = t - lastKeySpace < 250;
        lastKeySpace = t;
        if (! repeat) togglePause();
        return true;
    }
    if (k == juce::KeyPress::upKey || k == juce::KeyPress::downKey)
    {
        const auto& v = current.set.songs;
        if (v.empty()) return true;
        const int i = current.set.indexOfUid (selectedUid), d = k == juce::KeyPress::upKey ? -1 : 1;
        select (v[(size_t) (i < 0 ? (d > 0 ? 0 : (int) v.size() - 1) : juce::jlimit (0, (int) v.size() - 1, i + d))].uid);
        const int y = current.set.indexOfUid (selectedUid) * rowH;
        if (y < view.getViewPositionY()) view.setViewPosition (0, y);
        else if (y + rowH > view.getViewPositionY() + view.getHeight()) view.setViewPosition (0, y + rowH - view.getHeight());
        return true;
    }
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { undo(); return true; }
    if (k == juce::KeyPress ('s', juce::ModifierKeys::commandModifier, 0)) { savePreset(); return true; }
    return false;
}

void SetPage::refresh()
{
    const auto& set = current.set;
    // al lanzar un tema (a mano o encadenado) queda preparado el siguiente
    const int count = engine.launchCount.load(), act = engine.activeUid.load();
    if (act != lastActive) { lastActive = act; activeName = songFor (act) != nullptr ? songFor (act)->name : juce::String(); }
    if (count != lastLaunch)
    {
        lastLaunch = count;
        const int i = set.indexOfUid (act);
        selectedUid = i >= 0 && i + 1 < (int) set.songs.size() ? set.songs[(size_t) i + 1].uid : -1;
    }

    int firstOverlap = -1, other = -1;
    for (int i = 0; i < (int) juce::jmin (rows.size(), overlaps.size()); ++i)
    {
        const int o = overlaps[(size_t) i];
        if (o >= 0 && firstOverlap < 0) { firstOverlap = i; other = o; }
        rows[(size_t) i]->update (i, rows[(size_t) i]->uid == selectedUid, rows[(size_t) i]->uid == act, o >= 0);
    }
    const juce::String warnText = firstOverlap < 0 ? juce::String()
        : U ("Los temas ") + juce::String (firstOverlap + 1) + " y " + juce::String (other + 1) + U (" comparten timecode: revisa inicio y duración.");
    if (warnText != overlapText) { overlapText = warnText; repaint(); }

    const int sel = set.indexOfUid (selectedUid);
    go.setEnabled (sel >= 0);
    go.setButtonText (sel >= 0 ? "LANZAR  " + juce::String (sel + 1) + "  " + set.songs[(size_t) sel].name.substring (0, 32)
                               : set.songs.empty() ? juce::String ("LANZAR") : juce::String ("FIN DEL SET"));
    const auto st = (State) engine.state.load();
    const bool mine = engine.mode.load() == 2 && act >= 0;
    pause.setButtonText (mine && st == State::Pausa ? "SEGUIR" : mine && st == State::Parado ? "PLAY" : "PAUSA");
    pause.setEnabled (mine && st != State::Fin);
    stop.setEnabled (mine);
    undoBtn.setEnabled (! history.empty());

    const bool d = isDirty();
    if (d != wasDirty) { wasDirty = d; list.repaint(); repaint(); }
    save.setEnabled (d || current.rev == 0);
    del.setEnabled (current.rev > 0);
}

// =====================================================================  Presets
void SetPage::openPreset (Preset p, bool saved)
{
    current = std::move (p);
    if (saved) savedKey = current.contentKey();
    history.clear();
    editKey = -1;
    selectedUid = current.set.songs.empty() ? -1 : current.set.songs.front().uid;
    setName.setText (current.name, false);
    rate.setSelectedId (current.set.rate + 1, juce::dontSendNotification);
    rebuildRows();
    changed();
    list.repaint();
}

void SetPage::ifSafeToLeave (std::function<void()> go2)
{
    if (! isDirty() || (current.rev == 0 && current.set.songs.empty())) { go2(); return; }
    ask ("Cambios sin guardar", U ("«") + current.name + U ("» tiene cambios sin guardar."), { "GUARDAR", "DESCARTAR", "CANCELAR" },
         [safe = juce::Component::SafePointer<SetPage> (this), go2] (int r)
    {
        if (safe == nullptr || r == 2) return;
        if (r == 1) go2();
        else if (safe->current.rev == 0) safe->savePresetAs (go2);
        else if (safe->savePreset()) go2();
    });
}

bool SetPage::savePreset()
{
    if (current.rev == 0) { savePresetAs(); return false; }
    juce::String err;
    if (! library.save (current, err)) { showMessage (err); return false; }
    savedKey = current.contentKey();
    showMessage ("Guardado: " + current.name);
    rescan(); changed();
    return true;
}

void SetPage::savePresetAs (std::function<void()> then)
{
    askText ("Guardar preset como", current.rev == 0 ? current.name : current.name + " 2", "GUARDAR",
             [safe = juce::Component::SafePointer<SetPage> (this), then] (juce::String name)
    {
        if (safe == nullptr) return;
        juce::String err;
        if (! safe->library.saveAsNew (safe->current, name, err)) { safe->showMessage (err); return; }
        safe->savedKey = safe->current.contentKey();
        safe->setName.setText (name, false);
        safe->showMessage ("Guardado: " + name);
        safe->rescan(); safe->changed();
        if (then) then();
    });
}

void SetPage::deletePreset()
{
    ask ("Borrar preset", U ("«") + current.name + U ("» irá a la Papelera."), { "BORRAR", "CANCELAR" }, [safe = juce::Component::SafePointer<SetPage> (this)] (int r)
    {
        if (safe == nullptr || r != 0) return;
        for (auto& e : safe->entries)
            if (e.id == safe->current.id && ! e.file.moveToTrash()) { safe->showMessage ("No se pudo mover a la Papelera."); return; }
        safe->rescan();
        safe->openPreset (Preset::createNew(), true);
    });
}

void SetPage::importPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Importar preset", juce::File::getSpecialLocation (juce::File::userDesktopDirectory), "*.oscpreset");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() == juce::File()) return;
        Preset p; juce::String err;
        if (! library.importFile (fc.getResult(), p, err)) { showMessage (err); return; }
        rescan();
        openPreset (p, true);
        showMessage ("Importado: " + p.name);
    });
}

void SetPage::exportPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Exportar preset", juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                                       .getChildFile (juce::File::createLegalFileName (current.name) + ".oscpreset"), "*.oscpreset");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() == juce::File()) return;
        const auto f = fc.getResult().withFileExtension ("oscpreset");
        showMessage (PresetLibrary::write (f, current) ? "Exportado: " + f.getFileName() : "No se pudo exportar.");
    });
}

void SetPage::rescan() { entries = library.scan(); list.updateContent(); list.repaint(); }

void SetPage::paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool)
{
    if (i < 0 || i >= (int) entries.size()) return;
    const auto& e = entries[(size_t) i];
    const bool cur = e.id == current.id && current.rev > 0;
    if (cur) { g.setColour (accent); g.fillRect (0, 0, w, h); }
    g.setColour (cur ? ink : e.error.isNotEmpty() ? dim : text);
    g.setFont (sans (15.0f, cur));
    g.drawText (e.error.isNotEmpty() ? "No se puede leer" : e.name, 10, 0, w - 20 - (cur && wasDirty ? 74 : 0), h, juce::Justification::centredLeft);
    if (cur && wasDirty) { g.setFont (sans (12.5f)); g.drawText ("sin guardar", w - 84, 0, 74, h, juce::Justification::centredRight); }
}

void SetPage::listBoxItemClicked (int i, const juce::MouseEvent&)
{
    if (i < 0 || i >= (int) entries.size()) return;
    const auto e = entries[(size_t) i];
    if (e.error.isNotEmpty()) { showMessage (e.error); return; }
    if (e.id == current.id) return;
    ifSafeToLeave ([this, e]
    {
        Preset p; juce::String err;
        if (PresetLibrary::load (e.file, p, err)) { openPreset (p, true); showMessage ({}); }
        else showMessage (err);
    });
}

// =====================================================================  Dibujo
void SetPage::paint (juce::Graphics& g)
{
    if (view.isVisible() && ! twoLines)
    {
        const Cols c (header, false);
        auto cap = [&g] (juce::Rectangle<int> r, const juce::String& t) { caption (g, r.withTrimmedBottom (5), t); };
        cap (c.name, "Tema");
        cap (c.start, "Inicio  H : M : S : F");
        cap (c.dur, U ("Duración  H : M : S"));
        cap (c.end, "Al terminar");
    }
    g.setColour (line);
    if (view.isVisible()) g.fillRect (header.withTop (header.getBottom() - 1));
    if (! compact) heading (g, side, "Presets");

    if (rows.empty() && view.isVisible())
    {
        g.setColour (dim);
        g.setFont (sans (16.0f));
        g.drawFittedText (U ("Añade el primer tema y ponle su hora de inicio.\nSi dejas la duración a cero, el tema sigue hasta que lo pares."),
                          view.getBounds().reduced (12), juce::Justification::centred, 4);
    }
    if (overlapText.isNotEmpty())
    {
        g.setColour (warn);
        g.setFont (sans (13.0f));
        g.drawText (overlapText, header.getX(), go.getY() - 22, getWidth() - header.getX(), 18, juce::Justification::centredLeft);
    }
}

// Sólo mueve lo que ya existe: ni recrea filas ni toca el set, así que se puede cambiar en pleno directo.
void SetPage::resized()
{
    compact = getWidth() < 960;
    auto r = getLocalBounds().withTrimmedTop (compact ? 8 : 14);
    if (! compact)
    {
        side = r.removeFromRight (250);
        r.removeFromRight (32);
    }
    const bool presetsHere = ! compact || showPresets, songsHere = ! compact || ! showPresets;
    presetsBtn.setVisible (compact);
    presetsBtn.setToggleState (showPresets, juce::dontSendNotification);

    auto small = [] (juce::Component& c, juce::Rectangle<int> b) { c.setBounds (b.withSizeKeepingCentre (b.getWidth(), 32)); };
    auto top = r.removeFromTop (36);
    if (compact) { small (presetsBtn, top.removeFromRight (100)); top.removeFromRight (12); }
    const bool twoRows = r.getWidth() < 720;
    auto tools = top;
    // en ventanas estrechas, los botones de temas dejan su sitio a la lista de presets
    const bool showTools = songsHere || ! twoRows;
    for (juce::Component* c : { (juce::Component*) &undoBtn, (juce::Component*) &add, (juce::Component*) &rate }) c->setVisible (showTools);
    if (twoRows) { setName.setBounds (top); if (showTools) { r.removeFromTop (6); tools = r.removeFromTop (36); } }
    small (undoBtn, tools.removeFromRight (100)); tools.removeFromRight (8);
    small (add, tools.removeFromRight (130)); tools.removeFromRight (16);
    small (rate, twoRows ? tools.removeFromLeft (120) : tools.removeFromRight (120)); tools.removeFromRight (16);
    if (! twoRows) setName.setBounds (tools);

    r.removeFromBottom (compact ? 8 : 12);
    auto bottom = r.removeFromBottom (44);
    const int bw = r.getWidth() < 640 ? 84 : 120;
    go.setBounds (bottom.removeFromLeft (bottom.getWidth() - 2 * (bw + 8))); bottom.removeFromLeft (8);
    pause.setBounds (bottom.removeFromLeft (bw)); bottom.removeFromLeft (8);
    stop.setBounds (bottom);
    r.removeFromBottom (26);

    if (compact) side = r.withTrimmedTop (8);
    for (juce::Component* c : { (juce::Component*) &list, (juce::Component*) &save, (juce::Component*) &saveAs, (juce::Component*) &fresh,
                                (juce::Component*) &del, (juce::Component*) &imp, (juce::Component*) &exp, (juce::Component*) &message }) c->setVisible (presetsHere);
    view.setVisible (songsHere);

    // se queda a la vista el mismo tema aunque cambie el alto de las filas
    const double firstRow = (double) view.getViewPositionY() / rowH;
    twoLines = r.getWidth() < 740;
    rowH = twoLines ? 104 : 46;
    header = r.removeFromTop (twoLines ? 8 : 30);
    view.setBounds (r);
    const bool scroll = (int) rows.size() * rowH > r.getHeight();
    header.setWidth (r.getWidth() - (scroll ? 12 : 0));
    rowsHolder.setSize (header.getWidth(), (int) rows.size() * rowH);
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        rows[(size_t) i]->setBounds (0, i * rowH, rowsHolder.getWidth(), rowH);
        rows[(size_t) i]->resized();
        rows[(size_t) i]->repaint();
    }
    view.setViewPosition (0, juce::roundToInt (firstRow * rowH));

    layoutPresets (compact ? side : side.withTrimmedTop (34));
}

void SetPage::layoutPresets (juce::Rectangle<int> s)
{
    message.setBounds (s.removeFromBottom (compact ? 22 : 36));
    juce::Component* const buttons[] = { &save, &saveAs, &fresh, &del, &imp, &exp };
    const int perRow = s.getWidth() >= 480 ? 3 : 2, lines = 6 / perRow;
    auto area = s.removeFromBottom (lines * 40);
    s.removeFromBottom (2);
    const int bw = (area.getWidth() - (perRow - 1) * 8) / perRow;
    for (int i = 0; i < 6; ++i)
        buttons[i]->setBounds (area.getX() + (i % perRow) * (bw + 8), area.getY() + 6 + (i / perRow) * 40, bw, 32);
    list.setBounds (s);
}
} // namespace ltcapp
