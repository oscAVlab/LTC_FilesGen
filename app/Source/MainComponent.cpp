// Generador LTC — ventana, página LTC > MTC y Generador de Archivos
#include "MainComponent.h"
#include "BinaryData.h"

namespace ltcapp
{
using namespace colours;
// =====================================================================  LTC → MTC
MtcPage::MtcPage (Engine& e, juce::AudioDeviceManager& d, juce::PropertiesFile& p) : engine (e), dm (d), props (p)
{
    for (auto* b : { &modeLtc, &modeGen }) addAndMakeVisible (b);
    modeLtc.onClick = [this] { setMode (0); };
    modeGen.onClick = [this] { setMode (1); };
    dm.addChangeListener (this);

    for (auto* c : { &inCh, &gRate, &mtcRate, &fw }) addAndMakeVisible (c);
    addAndMakeVisible (inMeter);
    inCh.onChange = [this] { engine.inChannel = juce::jmax (0, inCh.getSelectedItemIndex()); save(); };

    for (int i = 0; i < tc::NumRates; ++i) gRate.addItem (tc::rate (i).label, i + 1);
    gRate.setSelectedId (props.getIntValue ("genRate", tc::R25) + 1, juce::dontSendNotification);
    if (gRate.getSelectedId() == 0) gRate.setSelectedId (tc::R25 + 1, juce::dontSendNotification);
    gRate.onChange = [this] { applyGenStart(); };

    styleEditor (gH, props.getValue ("gH", "0")); styleEditor (gM, props.getValue ("gM", "0"));
    styleEditor (gS, props.getValue ("gS", "0")); styleEditor (gF, props.getValue ("gF", "0"));
    for (auto* t : { &gH, &gM, &gS, &gF }) { addAndMakeVisible (t); t->onTextChange = [this] { applyGenStart(); }; }

    for (auto* b : { &play, &pause, &stop, &ff }) addAndMakeVisible (b);
    play.onClick = [this] { engine.play(); };
    pause.onClick = [this] { engine.pause(); };
    stop.onClick = [this] { engine.stop(); };
    ff.onClick = [this] { engine.sendFullFrameNow(); };

    mtcRate.addItem ("Auto (como el LTC)", 1);
    mtcRate.addItem ("24", 2); mtcRate.addItem ("25", 3); mtcRate.addItem ("29.97 Drop", 4); mtcRate.addItem ("30 (y 29.97 ND)", 5);
    mtcRate.setSelectedId (props.getIntValue ("mtcRate", 1), juce::dontSendNotification);
    if (mtcRate.getSelectedId() == 0) mtcRate.setSelectedId (1, juce::dontSendNotification);
    mtcRate.onChange = [this]
    {
        static const int map[] = { -1, tc::R24, tc::R25, tc::R2997DF, tc::R30 };
        engine.mtcRate = map[juce::jlimit (0, 4, mtcRate.getSelectedId() - 1)];
        save();
    };
    mtcRate.onChange();

    fw.addItem ("4 frames", 4); fw.addItem ("10 frames", 10); fw.addItem ("1 segundo", 25); fw.addItem ("3 segundos", 75);
    fw.setSelectedId (props.getIntValue ("fw", 10), juce::dontSendNotification);
    if (fw.getSelectedId() == 0) fw.setSelectedId (10, juce::dontSendNotification);
    fw.onChange = [this] { engine.freewheelFrames = fw.getSelectedId(); save(); };
    fw.onChange();

    addAndMakeVisible (offset);
    offset.setSliderStyle (juce::Slider::IncDecButtons);
    offset.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 80, 30);
    offset.setRange (-200.0, 200.0, 0.5);
    offset.setTextValueSuffix (" ms");
    offset.setValue (props.getDoubleValue ("offset", 0.0), juce::dontSendNotification);
    offset.onValueChange = [this] { engine.userOffsetMs = (float) offset.getValue(); save(); };
    engine.userOffsetMs = (float) offset.getValue();

    stats.setFont (sans (13.0f)); setTint (stats, Tint::Dim);
    addAndMakeVisible (stats);

    guide.setFont (sans (15.0f));
    guide.setJustificationType (juce::Justification::topLeft);
    guide.setText (U ("1. Puerto MTC: «osc[AV]lab MTC (virtual)» si Live está en este Mac, o tu interfaz MIDI.\n\n"
                      "2. En Live: Settings › Link, Tempo & MIDI, elige ese puerto y pon MIDI Sync Type = MIDI Timecode.\n\n"
                      "3. MIDI Timecode Rate: el que muestra arriba (o SMPTE All).\n\n"
                      "4. MIDI Timecode Offset: la hora del LTC que va en el compás 1 (ej. 01:00:00:00).\n\n"
                      "5. Activa EXT en la barra de control. Live sigue la posición; el tempo lo pones tú."), juce::dontSendNotification);
    addAndMakeVisible (guide);
    setNote.setFont (sans (15.0f));
    setNote.setJustificationType (juce::Justification::topLeft);
    setNote.setText (U ("Ahora manda el Set list. Elige una fuente aquí para volver a ella."), juce::dontSendNotification);
    addChildComponent (setNote);

    refreshChannels();
    ready = true;
    setMode (juce::jlimit (0, 1, props.getIntValue ("mode", 0)));
}

MtcPage::~MtcPage() { dm.removeChangeListener (this); }

void MtcPage::save()
{
    if (! ready) return;
    if (engine.mode.load() != 2) props.setValue ("mode", engine.mode.load());
    props.setValue ("inCh", inCh.getSelectedItemIndex());
    props.setValue ("mtcRate", mtcRate.getSelectedId());
    props.setValue ("fw", fw.getSelectedId());
    props.setValue ("offset", offset.getValue());
    props.setValue ("genRate", gRate.getSelectedId() - 1);
    props.setValue ("gH", gH.getText()); props.setValue ("gM", gM.getText());
    props.setValue ("gS", gS.getText()); props.setValue ("gF", gF.getText());
}

void MtcPage::setMode (int m)
{
    engine.setMode (m);
    applyGenStart();
    save();
    showMode();
}

void MtcPage::showMode()
{
    const int m = engine.mode.load();
    shownMode = m;
    modeLtc.setToggleState (m == 0, juce::dontSendNotification);
    modeGen.setToggleState (m == 1, juce::dontSendNotification);
    for (juce::Component* c : { (juce::Component*) &gH, (juce::Component*) &gM, (juce::Component*) &gS, (juce::Component*) &gF,
                                (juce::Component*) &gRate, (juce::Component*) &play, (juce::Component*) &pause, (juce::Component*) &stop })
        c->setVisible (m == 1);
    inCh.setVisible (m == 0); inMeter.setVisible (m == 0);
    setNote.setVisible (m == 2);
    resized(); repaint();
}

void MtcPage::applyGenStart()
{
    const int rid = juce::jmax (0, gRate.getSelectedId() - 1);
    const auto& r = tc::rate (rid);
    tc::Label l { juce::jlimit (0, 23, intOf (gH)), juce::jlimit (0, 59, intOf (gM)), juce::jlimit (0, 59, intOf (gS)), juce::jlimit (0, r.n - 1, intOf (gF)) };
    engine.genRate = rid;
    engine.genStart = tc::labelToAbs (l, r);
    if (engine.mode.load() == 1 && ! engine.running.load()) engine.stop();
    save();
}

void MtcPage::refreshChannels()
{
    if (auto* dev = dm.getCurrentAudioDevice()) OutputBar::fillChannels (inCh, dev->getInputChannelNames(), dev->getActiveInputChannels(), props.getIntValue ("inCh", 0));
    else OutputBar::fillChannels (inCh, {}, {}, 0);
    engine.inChannel = juce::jmax (0, inCh.getSelectedItemIndex());
}

void MtcPage::refresh()
{
    if (engine.mode.load() != shownMode) showMode();
    stats.setText ("Quarter Frames: " + juce::String (engine.qfCount.load()) + "     Full Frames: " + juce::String (engine.ffCount.load()), juce::dontSendNotification);
    inMeter.setLevel (engine.inLevel.load());
}

void MtcPage::paint (juce::Graphics& g)
{
    heading (g, cols[0], "Fuente");
    heading (g, cols[1], "Ajustes MTC");
    heading (g, cols[2], "Ableton Live");
    captionAbove (g, inCh, "Canal LTC");
    captionAbove (g, gH, "Inicio  H : M : S : F");
    captionAbove (g, gRate, "Frame rate");
    captionAbove (g, mtcRate, "Rate MTC");
    captionAbove (g, fw, "Freewheel");
    captionAbove (g, offset, U ("Compensación extra"));
}

int MtcPage::heightFor (int width) { return layout (width, false); }
void MtcPage::resized() { layout (getWidth(), true); }

int MtcPage::layout (int width, bool apply)
{
    const int H = 34;
    std::array<juce::Rectangle<int>, 3> c3;
    const int total = 22 + flowColumns ({ 0, 22, width, 0 }, { 254, 246, width >= 580 && width < 880 ? 210 : 280 }, c3) + 12;
    if (! apply) return total;
    cols = c3;

    auto c = cols[0].withTrimmedTop (36);
    auto seg = c.removeFromTop (H);
    modeLtc.setBounds (seg.removeFromLeft (seg.getWidth() / 2));
    modeGen.setBounds (seg);
    c.removeFromTop (30);
    setNote.setBounds (c.withHeight (60).translated (-5, -14));
    auto in = c.withHeight (H);
    inCh.setBounds (in.removeFromLeft (in.getWidth() / 2 - 6)); in.removeFromLeft (12);
    inMeter.setBounds (in.withSizeKeepingCentre (in.getWidth(), 12));

    auto row = c.removeFromTop (44);
    const int fw4 = (row.getWidth() - 3 * 8) / 4;
    for (auto* t : { &gH, &gM, &gS, &gF }) { t->setBounds (row.removeFromLeft (fw4)); row.removeFromLeft (8); }
    c.removeFromTop (28);
    gRate.setBounds (c.removeFromTop (H));
    c.removeFromTop (12);
    auto b = c.removeFromTop (H);
    const int bw = (b.getWidth() - 16) / 3;
    play.setBounds (b.removeFromLeft (bw)); b.removeFromLeft (8);
    pause.setBounds (b.removeFromLeft (bw)); b.removeFromLeft (8);
    stop.setBounds (b);

    auto o = cols[1].withTrimmedTop (36 + 24);
    auto rr = o.removeFromTop (H);
    mtcRate.setBounds (rr.removeFromLeft (rr.getWidth() / 2 - 6)); rr.removeFromLeft (12);
    fw.setBounds (rr);
    o.removeFromTop (30);
    offset.setBounds (o.removeFromTop (H).removeFromLeft (200));
    o.removeFromTop (16);
    ff.setBounds (o.removeFromTop (H));
    o.removeFromTop (12);
    stats.setBounds (o.removeFromTop (24).translated (-5, 0));

    guide.setBounds (cols[2].withTrimmedTop (34).translated (-5, 0));
    return total;
}

// =====================================================================  Generar archivos
FilesPage::FilesPage (juce::PropertiesFile& p) : juce::Thread ("LTC files"), props (p)
{
    styleEditor (offH, "0"); styleEditor (offM, "0"); styleEditor (offS, "0"); styleEditor (offF, "0");
    styleEditor (durH, "0"); styleEditor (durM, "5"); styleEditor (durS, "0");
    styleEditor (numFiles, "1"); styleEditor (intH, "1"); styleEditor (intM, "0");
    for (auto* e : { &offH, &offM, &offS, &offF, &durH, &durM, &durS, &numFiles, &intH, &intM }) addAndMakeVisible (e);
    fps.addItemList ({ "23.976", "24", "25", "29.97", "30" }, 1); fps.setSelectedId (4);
    sync.addItemList ({ "Non-Drop (NDF)", "Drop Frame (DF)" }, 1); sync.setSelectedId (1);
    bits.addItemList ({ "16-bit", "24-bit" }, 1); bits.setSelectedId (2);
    srate.addItemList ({ "44.1 kHz", "48 kHz", "96 kHz" }, 1); srate.setSelectedId (2);
    fps.onChange = [this] { sync.setEnabled (fps.getSelectedId() == 4); if (! sync.isEnabled()) sync.setSelectedId (1); };
    for (auto* c : { &fps, &sync, &bits, &srate }) addAndMakeVisible (c);
    addAndMakeVisible (gen);
    gen.setColour (juce::TextButton::buttonColourId, accent);
    gen.setColour (juce::TextButton::textColourOffId, ink);
    gen.onClick = [this] { start(); };
    status.setFont (sans (13.0f)); setTint (status, Tint::Dim);
    addAndMakeVisible (status);
}

FilesPage::~FilesPage() { stopThread (3000); }

void FilesPage::start()
{
    if (isThreadRunning()) return;
    chooser = std::make_unique<juce::FileChooser> ("Carpeta de destino",
        juce::File (props.getValue ("filesDir", juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getFullPathName())));
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() == juce::File()) return;
        outDir = fc.getResult();
        props.setValue ("filesDir", outDir.getFullPathName());
        gen.setEnabled (false);
        startThread();
    });
}

static juce::String cleanName (int h, int m, int s, int f = 0)
{
    juce::StringArray p;
    if (h > 0) p.add (juce::String (h) + "h");
    if (m > 0) p.add (juce::String (m) + "m");
    if (s > 0) p.add (juce::String (s) + "s");
    if (f > 0) p.add (juce::String (f) + "f");
    return p.isEmpty() ? juce::String ("0s") : p.joinIntoString (" ");
}

void FilesPage::run()
{
    const juce::String fpsStr = fps.getText();
    const bool df = sync.getSelectedId() == 2 && fpsStr == "29.97";
    const int rid = fpsStr == "23.976" ? tc::R2398 : fpsStr == "24" ? tc::R24 : fpsStr == "25" ? tc::R25 : fpsStr == "30" ? tc::R30 : (df ? tc::R2997DF : tc::R2997ND);
    const auto& r = tc::rate (rid);
    const double sr = srate.getSelectedId() == 1 ? 44100.0 : srate.getSelectedId() == 3 ? 96000.0 : 48000.0;
    const int bd = bits.getSelectedId() == 1 ? 16 : 24;
    const int n = juce::jmax (1, intOf (numFiles));
    const int oH = intOf (offH), oM = intOf (offM), oS = intOf (offS), oF = intOf (offF);
    const int dH = intOf (durH), dM = intOf (durM), dS = intOf (durS);
    const int iH = intOf (intH), iM = intOf (intM);
    const double secs = dH * 3600.0 + dM * 60.0 + dS;
    const juce::String syncStr = df ? "DF" : "NDF";
    const juce::String fpsSuffix = " _ " + fpsStr + " " + syncStr + "fps";
    const juce::String dur = cleanName (dH, dM, dS);

    juce::File dir = outDir;
    if (n > 1) { dir = outDir.getChildFile ("LTC_Bundle(" + juce::String (n) + "files at " + fpsStr + syncStr + ") | oscLAB"); dir.createDirectory(); }

    juce::WavAudioFormat wav;
    juce::String err;
    for (int i = 0; i < n && ! threadShouldExit(); ++i)
    {
        int h = oH + (n > 1 ? i * iH : 0), m = oM + (n > 1 ? i * iM : 0);
        while (m >= 60) { ++h; m -= 60; }
        h %= 24;
        const juce::String name = (n > 1 ? juce::String (i + 1) + "_" : juce::String()) + "LTC_Off " + cleanName (h, m, oS, oF)
                                  + " _ Dur " + dur + fpsSuffix + " | oscLAB.wav";
        juce::MessageManager::callAsync ([this, i, n] { status.setText ("Generando " + juce::String (i + 1) + "/" + juce::String (n) + "...", juce::dontSendNotification); });
        auto file = dir.getChildFile (name);
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> os (file.createOutputStream());
        if (os == nullptr) { err = "No se pudo escribir " + file.getFullPathName(); break; }
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 1, bd, {}, 0));
        if (w == nullptr) { err = "Error de formato"; break; }
        os.release();
        tc::LtcEncoder enc;
        const double start = (double) tc::labelToAbs ({ h, m, oS, juce::jmin (oF, r.n - 1) }, r);
        const double step = r.real / sr;
        const int64_t total = (int64_t) (secs * sr);
        juce::AudioBuffer<float> buf (1, 8192);
        for (int64_t pos = 0; pos < total && ! threadShouldExit(); pos += 8192)
        {
            const int len = (int) juce::jmin ((int64_t) 8192, total - pos);
            enc.render (buf.getWritePointer (0), len, start + step * (double) pos, step, r, 0.5f);
            w->writeFromAudioSampleBuffer (buf, 0, len);
        }
    }
    juce::MessageManager::callAsync ([this, err, dir]
    {
        gen.setEnabled (true);
        status.setText (err.isNotEmpty() ? err : "Listo: " + dir.getFullPathName(), juce::dontSendNotification);
        if (err.isEmpty()) dir.revealToUser();
    });
}

void FilesPage::paint (juce::Graphics& g)
{
    heading (g, cols[0], "Tiempo");
    heading (g, cols[1], "Formato");
    heading (g, cols[2], "Varios archivos");
    captionAbove (g, offH, "Offset inicial  H : M : S : F");
    captionAbove (g, durH, U ("Duración por archivo  H : M : S"));
    captionAbove (g, fps, "FPS"); captionAbove (g, sync, "Modo sync"); captionAbove (g, bits, "Bit depth"); captionAbove (g, srate, "Sample rate");
    captionAbove (g, numFiles, U ("Número de archivos")); captionAbove (g, intH, "Intervalo  H : M");
}

void FilesPage::resized() { layout (getWidth(), true); }

int FilesPage::layout (int width, bool apply)
{
    std::array<juce::Rectangle<int>, 3> c3;
    const int total = 20 + flowColumns ({ 0, 20, width, 0 }, { 188, 168, 110 }, c3);
    if (! apply) return total + 28 + 50 + 40;
    cols = c3;
    juce::Rectangle<int> bottom (0, total + 28, width, 50);
    auto row4 = [] (juce::Rectangle<int> row, std::initializer_list<juce::Component*> cs)
    {
        const int n = (int) cs.size(), cw = (row.getWidth() - (n - 1) * 8) / n;
        for (auto* c : cs) { c->setBounds (row.removeFromLeft (cw)); row.removeFromLeft (8); }
    };
    auto a = cols[0].withTrimmedTop (36 + 30);
    row4 (a.removeFromTop (44), { &offH, &offM, &offS, &offF });
    a.removeFromTop (34);
    row4 (a.removeFromTop (44), { &durH, &durM, &durS });
    auto b = cols[1].withTrimmedTop (36 + 30);
    row4 (b.removeFromTop (34), { &fps, &sync });
    b.removeFromTop (34);
    row4 (b.removeFromTop (34), { &bits, &srate });
    auto c = cols[2].withTrimmedTop (36 + 30);
    auto rr = c.removeFromTop (44);
    numFiles.setBounds (rr.removeFromLeft (rr.getWidth() / 2 - 6)); rr.removeFromLeft (12);
    intH.setBounds (rr.removeFromLeft (rr.getWidth() / 2 - 4)); rr.removeFromLeft (8);
    intM.setBounds (rr);
    const bool narrow = width < 580;
    gen.setBounds (narrow ? bottom : bottom.removeFromRight (320));
    status.setBounds (narrow ? bottom.translated (0, 52).withHeight (30) : bottom);
    return total + 28 + 50 + 40;
}

// =====================================================================  Ventana
juce::PropertiesFile& MainComponent::initProps()
{
    // antes que las páginas: así miden y guardan en caché las fuentes de la marca, no las del sistema
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    juce::Typeface::clearTypefaceCache();
    juce::PropertiesFile::Options o;
    o.applicationName = "osc[AV]lab LTC";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    o.folderName = "osc[AV]lab LTC";
    appProps.setStorageParameters (o);
    auto* p = appProps.getUserSettings();
    std::unique_ptr<juce::XmlElement> xml (p->getXmlValue ("audio"));
    dm.initialise (8, 8, xml.get(), true);
    return *p;
}

static juce::File workingFile (juce::ApplicationProperties& p) { return p.getUserSettings()->getFile().getSiblingFile ("Set actual.oscpreset"); }

MainComponent::MainComponent()
    : mtc (engine, dm, initProps()), files (*appProps.getUserSettings()), set (engine, PresetLibrary::defaultFolder(), workingFile (appProps)),
      outputs (engine, midiOut, dm, *appProps.getUserSettings())
{
    logoLight = juce::ImageCache::getFromMemory (BinaryData::logotipoclaro_png, BinaryData::logotipoclaro_pngSize);
    logoDark = juce::ImageCache::getFromMemory (BinaryData::logotipooscuro_png, BinaryData::logotipooscuro_pngSize);
    setWantsKeyboardFocus (true);
    for (int i = 0; i < 3; ++i)
    {
        addAndMakeVisible (tabs[i]);
        tabs[i].setWantsKeyboardFocus (false);
        tabs[i].onClick = [this, i] { showPage (i); };
    }
    addAndMakeVisible (theme);
    theme.setWantsKeyboardFocus (false);
    theme.onClick = [this] { setDark (! dark); };
    mtcView.setViewedComponent (&mtc, false);
    filesView.setViewedComponent (&files, false);
    for (auto* v : { &mtcView, &filesView })
    {
        v->setScrollBarsShown (true, false);
        v->setScrollBarThickness (10);
        v->setWantsKeyboardFocus (false);
    }
    outputs.onToggle = [this] { resized(); repaint(); };
    for (juce::Component* c : { (juce::Component*) &mtcView, (juce::Component*) &filesView, (juce::Component*) &set, (juce::Component*) &clock, (juce::Component*) &outputs })
        addChildComponent (c);
    dm.addAudioCallback (&engine);
    setSize (1240, 780);
    setDark (true);                      // herramienta de directo: siempre arranca en dark
    showPage (appProps.getUserSettings()->getIntValue ("page", 0));
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    dm.removeAudioCallback (&engine);
    if (auto xml = dm.createStateXml()) appProps.getUserSettings()->setValue ("audio", xml.get());
    appProps.saveIfNeeded();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

void MainComponent::timerCallback()
{
    mtc.refresh(); set.refresh(); outputs.refresh();
    clock.setSongName (engine.mode.load() == 2 ? set.activeSongName() : juce::String());
    clock.refresh();
}

void MainComponent::showPage (int p)
{
    page = juce::jlimit (0, 2, p);
    resized();
    for (int i = 0; i < 3; ++i) tabs[i].setToggleState (i == page, juce::dontSendNotification);
    appProps.getUserSettings()->setValue ("page", page);
    if (isShowing()) grabKeyboardFocus();
}

void MainComponent::setDark (bool d)
{
    look.applyTheme (d);
    theme.setButtonText (d ? "PAPER" : "DARK");
    sendLookAndFeelChange();
    restyleTree (*this);
    if (auto* w = findParentComponentOfClass<juce::ResizableWindow>()) w->setBackgroundColour (bg);
    repaint();
}

bool MainComponent::keyPressed (const juce::KeyPress& k) { return page == 2 && set.handleKey (k); }

// Marca osc[AV]lab: geometría medida en el archivo oficial (676 x 450, trazo 45)
static void drawMark (juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::Path brackets, wave;
    brackets.addPath (juce::Drawable::parseSVGPath ("M104 0H0V450H104V405H45V45H104ZM572 0H676V450H572V405H631V45H572Z"));
    juce::Path w = juce::Drawable::parseSVGPath ("M122 243.4L236.6 80.6L439.5 369.5L553.4 206.8");
    juce::PathStrokeType (45.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (wave, w);
    const auto t = juce::AffineTransform::scale (r.getWidth() / 676.0f).translated (r.getX(), r.getY());
    g.setColour (text);   g.fillPath (brackets, t);
    g.setColour (accent); g.fillPath (wave, t);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (panel);
    auto r = getLocalBounds().reduced (margin, 0);
    auto head = r.removeFromTop (juce::jmin (headH, 64));
    drawMark (g, juce::Rectangle<float> (30.0f, 20.0f).withCentre ({ (float) head.getX() + 15.0f, (float) head.getCentreY() }));
    head.removeFromLeft (30 + 16);
    g.setColour (text);
    const auto f = sans (22.0f, true);
    g.setFont (f);
    g.drawText ("Generador LTC", head, juce::Justification::centredLeft);
    g.setColour (line);
    g.fillRect (0, headH, getWidth(), 1);

    // pie: versión y logotipo completo, pequeño, abajo a la derecha
    auto foot = r.removeFromBottom (footH);
    const auto& logo = dark ? logoDark : logoLight;
    if (logo.isValid())
    {
        const float w = 68.0f, h = w * (float) logo.getHeight() / (float) logo.getWidth();
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f);
        g.drawImage (logo, juce::Rectangle<float> ((float) foot.getRight() - w, (float) foot.getCentreY() - h / 2, w, h));
    }
    g.setColour (dim);
    g.setFont (sans (12.5f));
    g.drawText (juce::String ("v") + OSCAVLAB_VERSION, foot, juce::Justification::centredLeft);
}

void MainComponent::resized()
{
    if (getWidth() <= 0) return;
    const bool narrow = getWidth() < 860, low = getHeight() < 700;
    margin = getWidth() < 700 ? 16 : 32;
    headH = narrow ? 98 : 64;
    footH = low ? 28 : 36;

    auto r = getLocalBounds().reduced (margin, 0);
    auto head = r.removeFromTop (headH);
    auto bar = head.removeFromTop (narrow ? 54 : headH);
    theme.setBounds (bar.removeFromRight (80).withSizeKeepingCentre (80, 32));
    bar.removeFromRight (20);
    auto t = narrow ? head.removeFromTop (34) : bar.removeFromRight (450).withSizeKeepingCentre (450, 32);
    const int tw = t.getWidth() / 3;
    for (int i = 0; i < 3; ++i) tabs[i].setBounds (i == 2 ? t : t.removeFromLeft (tw));
    r.removeFromTop (1);
    r.removeFromBottom (footH);

    bool showPageArea = true;
    clock.setVisible (page != 1); outputs.setVisible (page != 1);
    if (page != 1)
    {
        clock.setBounds (r.removeFromTop (low || getWidth() < 700 ? 88 : 124));
        outputs.setCollapsible (low || r.getWidth() < 1056);
        const int oh = outputs.heightFor (r.getWidth());
        // desplegadas en una ventana pequeña ocupan el sitio de la página mientras están abiertas
        showPageArea = oh <= 74 || r.getHeight() - oh >= 320;
        outputs.setBounds (showPageArea ? r.removeFromBottom (oh) : r);
        outputs.resized();
    }
    mtcView.setVisible (page == 0 && showPageArea);
    filesView.setVisible (page == 1);
    set.setVisible (page == 2 && showPageArea);

    auto fit = [&r] (juce::Viewport& v, auto& content)
    {
        v.setBounds (r);
        const int full = content.heightFor (r.getWidth());
        const int w = full > r.getHeight() ? r.getWidth() - 16 : r.getWidth();
        content.setSize (w, juce::jmax (r.getHeight(), content.heightFor (w)));
    };
    if (page == 0) fit (mtcView, mtc);
    if (page == 1) fit (filesView, files);
    if (page == 2) set.setBounds (r);
}

// =====================================================================  Escala
float ScaledContent::scaleFor (int w, int h)
{
    const float grow = juce::jmin ((float) w / 1240.0f, (float) h / 780.0f);
    if (grow > 1.0f) return juce::jmin (grow, 3.0f);
    return juce::jlimit (0.7f, 1.0f, juce::jmin ((float) w / 520.0f, (float) h / 600.0f));
}

void ScaledContent::resized()
{
    const float s = scaleFor (getWidth(), getHeight());
    main.setTransform (juce::AffineTransform::scale (s));
    main.setBounds (0, 0, (int) std::ceil ((float) getWidth() / s), (int) std::ceil ((float) getHeight() / s));
}
} // namespace ltcapp
