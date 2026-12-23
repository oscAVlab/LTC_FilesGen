// Generador LTC — piezas de interfaz compartidas
#include "Widgets.h"

namespace ltcapp
{
using namespace colours;

juce::Font mono (float size) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain)); }
juce::Font sans (float size, bool bold) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }

void heading (juce::Graphics& g, juce::Rectangle<int> col, const juce::String& t)
{
    g.setColour (accentText);
    g.setFont (sans (15.0f, true));
    g.drawText (t, col.removeFromTop (22), juce::Justification::centredLeft);
    g.setColour (line);
    g.fillRect (col.getX(), col.getY() + 2, col.getWidth(), 1);
}
void caption (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    g.setColour (dim);
    g.setFont (sans (12.5f));
    g.drawText (t, r, juce::Justification::bottomLeft);
}
void captionAbove (juce::Graphics& g, const juce::Component& c, const juce::String& t)
{
    if (c.isVisible()) caption (g, c.getBounds().translated (0, -22).withHeight (19).withWidth (juce::jmax (c.getWidth(), 340)), t);
}
void styleEditor (juce::TextEditor& e, const juce::String& v)
{
    e.setFont (mono (18.0f));
    e.setInputRestrictions (4, "0123456789");
    e.setJustification (juce::Justification::centred);
    e.setSelectAllWhenFocused (true);
    e.setText (v, false);
    e.applyFontToAllText (mono (18.0f));
}

void releaseKeyboard (juce::Component& from)
{
    for (auto* p = from.getParentComponent(); p != nullptr; p = p->getParentComponent())
        if (p->getWantsKeyboardFocus()) { p->grabKeyboardFocus(); return; }
}

int flowColumns (juce::Rectangle<int> area, const std::array<int, 3>& h, std::array<juce::Rectangle<int>, 3>& out)
{
    const int gap = 36, w = area.getWidth(), x = area.getX(), y = area.getY();
    if (w >= 880)
    {
        const int cw = (w - 2 * gap) / 3;
        for (int i = 0; i < 3; ++i) out[(size_t) i] = { x + i * (cw + gap), y, i == 2 ? w - 2 * (cw + gap) : cw, h[(size_t) i] };
        return juce::jmax (h[0], h[1], h[2]);
    }
    if (w >= 580)
    {
        const int cw = (w - gap) / 2, top = juce::jmax (h[0], h[1]);
        out[0] = { x, y, cw, h[0] };
        out[1] = { x + cw + gap, y, w - cw - gap, h[1] };
        out[2] = { x, y + top + 28, w, h[2] };
        return top + 28 + h[2];
    }
    int yy = y;
    for (int i = 0; i < 3; ++i) { out[(size_t) i] = { x, yy, w, h[(size_t) i] }; yy += h[(size_t) i] + 28; }
    return yy - 28 - y;
}

void setTint (juce::Label& l, Tint t)
{
    l.getProperties().set ("tint", (int) t);
    l.setColour (juce::Label::textColourId, t == Tint::Dim ? dim : text);
}

void restyleTree (juce::Component& c)
{
    if (auto* e = dynamic_cast<juce::TextEditor*> (&c)) e->applyColourToAllText (text);
    if (auto* l = dynamic_cast<juce::Label*> (&c))
        if (l->getProperties().contains ("tint")) setTint (*l, (Tint) (int) l->getProperties()["tint"]);
    for (auto* k : c.getChildren()) restyleTree (*k);
}

// ---------------------------------------------------------------- diálogos
static juce::AlertWindow* makeWindow (const juce::String& title, const juce::String& message)
{
    return new juce::AlertWindow (title, message, juce::MessageBoxIconType::NoIcon);
}

void ask (const juce::String& title, const juce::String& message, const juce::StringArray& buttons, std::function<void (int)> done)
{
    auto* w = makeWindow (title, message);
    const int last = buttons.size() - 1;
    for (int i = 0; i <= last; ++i)
        w->addButton (buttons[i], i == last ? 0 : i + 1, i == 0 ? juce::KeyPress (juce::KeyPress::returnKey) : juce::KeyPress(),
                      i == last ? juce::KeyPress (juce::KeyPress::escapeKey) : juce::KeyPress());
    w->enterModalState (true, juce::ModalCallbackFunction::create ([done, last] (int r) { if (done) done (r == 0 ? last : r - 1); }), true);
}

void askText (const juce::String& title, const juce::String& value, const juce::String& okLabel, std::function<void (juce::String)> done)
{
    auto* w = makeWindow (title, {});
    w->addTextEditor ("t", value);
    w->getTextEditor ("t")->setInputRestrictions (80);
    w->addButton (okLabel, 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([done, w] (int r)
    {
        const auto t = w->getTextEditorContents ("t").trim();
        if (r == 1 && t.isNotEmpty()) done (t);
    }), true);
}

// ---------------------------------------------------------------- piezas pequeñas
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (field); g.fillRect (r);
    g.setColour (line); g.drawRect (r, 1.0f);
    const float db = level > 0 ? 20.0f * std::log10 (level) : -99.0f;
    const float w = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setColour (accent); g.fillRect (r.reduced (2).withWidth ((r.getWidth() - 4) * w));
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const auto c = r.getCentre();
    if (icon == Play)
    {
        const bool on = getToggleState();
        auto fill = on ? accent : panel2;
        if (over || down) fill = fill.contrasting (down ? 0.14f : 0.06f);
        g.setColour (fill); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (line); g.drawRoundedRectangle (r, 3.0f, 1.0f);
        juce::Path p; p.addTriangle (c.x - 5, c.y - 7, c.x - 5, c.y + 7, c.x + 7, c.y);
        g.setColour (on ? ink : colours::text); g.fillPath (p);
    }
    else
    {
        g.setColour (over ? colours::text : dim);
        g.drawLine (c.x - 5, c.y - 5, c.x + 5, c.y + 5, 1.6f);
        g.drawLine (c.x - 5, c.y + 5, c.x + 5, c.y - 5, 1.6f);
    }
}

TimeBoxes::TimeBoxes (int n) : num (n)
{
    static const char* const titles[] = { "Horas", "Minutos", "Segundos", "Frames" };
    for (int i = 0; i < num; ++i)
    {
        auto& b = box[(size_t) i];
        styleEditor (b, "00");
        b.setFont (mono (15.0f));
        b.applyFontToAllText (mono (15.0f));
        b.setInputRestrictions (2, "0123456789");
        b.setTitle (titles[i]);
        addAndMakeVisible (b);
        b.onTextChange = [this, i]
        {
            if (setting) return;
            if (onChange) onChange();
            if (i + 1 < num && box[(size_t) i].getText().length() == 2) box[(size_t) i + 1].grabKeyboardFocus();
        };
        b.onFocusLost = [this, i] { box[(size_t) i].setHighlightedRegion ({}); if (onDone) onDone(); };
        b.onReturnKey = b.onEscapeKey = [this] { releaseKeyboard (*this); };
    }
}
void TimeBoxes::setValues (std::array<int, 4> v)
{
    const juce::ScopedValueSetter<bool> sv (setting, true);
    for (int i = 0; i < num; ++i) box[(size_t) i].setText (juce::String (v[(size_t) i]).paddedLeft ('0', 2), false);
}
std::array<int, 4> TimeBoxes::getValues() const
{
    std::array<int, 4> v {};
    for (int i = 0; i < num; ++i) v[(size_t) i] = intOf (box[(size_t) i]);
    return v;
}
void TimeBoxes::setWarning (bool w)
{
    if (w == warning) return;
    warning = w;
    repaint();
}
void TimeBoxes::paint (juce::Graphics& g)
{
    g.setColour (dim); g.setFont (mono (14.0f));
    for (int i = 0; i + 1 < num; ++i)
        g.drawText (":", box[(size_t) i].getRight(), 0, box[(size_t) i + 1].getX() - box[(size_t) i].getRight(), getHeight(), juce::Justification::centred);
    if (warning) { g.setColour (warn); g.fillRect (0, getHeight() - 2, getWidth(), 2); }
}
void TimeBoxes::resized()
{
    auto r = getLocalBounds().withTrimmedBottom (3);
    const int gap = 9, w = (r.getWidth() - gap * (num - 1)) / num;
    for (int i = 0; i < num; ++i) { box[(size_t) i].setBounds (r.removeFromLeft (w)); r.removeFromLeft (gap); }
}

// ---------------------------------------------------------------- reloj
void ClockView::refresh()
{
    const int rid = engine.displayRate.load(), m = engine.mode.load();
    const auto& r = tc::rate (rid);
    const double pos = engine.displayPos.load(), end = engine.cueEnd.load(), start = engine.cueStart.load();
    const bool run = engine.running.load();
    const bool any = run || m == 1 || engine.activeUid.load() >= 0 || engine.haveLtc.load();
    tcText = any ? juce::String (tc::format (tc::absToLabel ((int64_t) std::floor (pos), r), r.df)) : juce::String ("00:00:00:00");

    static const char* const names[] = { "PARADO", "BUSCANDO LTC", "LOCK", "FREEWHEEL", "SIN SEÑAL", "PLAY", "PAUSA", "RELOCATE", "FIN DEL TEMA" };
    const auto st = (State) engine.state.load();
    stateText = U (names[(int) st]);
    stateOk = st == State::Lock || st == State::Play || st == State::Relocate;

    rateText = infoText = leftText = {};
    progress = -1;
    if (run)
    {
        const int sel = engine.mtcRate.load();
        static const char* const codes[] = { "24", "25", "29.97 DF", "30" };
        rateText = juce::String (r.label) + " fps, MTC " + codes[tc::rate (sel >= 0 ? sel : rid).mtcCode];
        if (m == 0) infoText = "jitter " + juce::String (engine.jitterMs.load(), 2) + " ms, velocidad " + juce::String (engine.speed.load() * 100.0, 2)
                             + "%, latencia compensada " + juce::String (engine.compMs.load(), 1) + " ms";
    }
    else if (any && m != 0) rateText = juce::String (r.label) + " fps";

    if (m == 2 && end > start)
    {
        progress = juce::jlimit (0.0, 1.0, (pos - start) / (end - start));
        const int left = (int) std::ceil (juce::jmax (0.0, (end - pos) / r.real - 1.0e-6));
        leftText = "quedan " + (left >= 3600 ? juce::String (left / 3600) + ":" : juce::String()) + juce::String::formatted ("%02d:%02d", (left / 60) % 60, left % 60);
    }
    repaint();
}

void ClockView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    auto base = r.removeFromBottom (3);
    g.setColour (line);
    g.fillRect (base.withTop (base.getBottom() - 1));
    if (progress >= 0) { g.setColour (accent); g.fillRect (base.withWidth (juce::roundToInt (base.getWidth() * progress))); }

    const bool small = r.getHeight() < 110;
    auto side = r.removeFromRight (r.getWidth() * 36 / 100).withTrimmedTop (small ? 4 : 12);
    if (song.isNotEmpty())
    {
        g.setColour (text);
        g.setFont (sans (20.0f, true));
        g.drawText (song, r.removeFromTop (small ? 26 : 30).withTrimmedTop (4), juce::Justification::centredLeft);
    }
    g.setColour (text);
    g.setFont (mono ((float) juce::jmin (84, r.getHeight() - 8, r.getWidth() / 7)));
    g.drawText (tcText, r, juce::Justification::centredLeft);

    auto pill = side.removeFromTop (small ? 26 : 32).removeFromRight (160);
    g.setColour (stateOk ? accent : line);
    if (stateOk) g.fillRoundedRectangle (pill.toFloat(), 3.0f); else g.drawRoundedRectangle (pill.toFloat().reduced (0.5f), 3.0f, 1.0f);
    g.setColour (stateOk ? ink : dim);
    g.setFont (sans (14.0f, true));
    g.drawText (stateText, pill, juce::Justification::centred);
    if (leftText.isNotEmpty())
    {
        g.setColour (text);
        g.setFont (mono (small ? 18.0f : 22.0f));
        g.drawText (leftText, side.removeFromTop (small ? 26 : 34), juce::Justification::centredRight);
    }
    g.setColour (dim);
    g.setFont (sans (13.0f));
    g.drawText (rateText, side.removeFromTop (22), juce::Justification::centredRight);
    if (side.getHeight() >= 16) g.drawFittedText (infoText, side.removeFromTop (34), juce::Justification::topRight, 2);
}

// ---------------------------------------------------------------- salidas
OutputBar::OutputBar (Engine& e, MidiOut& m, juce::AudioDeviceManager& d, juce::PropertiesFile& p) : engine (e), midi (m), dm (d), props (p)
{
    for (juce::Component* c : { (juce::Component*) &audioBtn, (juce::Component*) &refreshBtn, (juce::Component*) &dest, (juce::Component*) &outCh,
                                (juce::Component*) &ltcOut, (juce::Component*) &outMeter }) { addAndMakeVisible (c); c->setWantsKeyboardFocus (false); }
    addChildComponent (toggle);
    toggle.setWantsKeyboardFocus (false);
    toggle.onClick = [this] { open = ! open; toggle.setToggleState (open, juce::dontSendNotification); if (onToggle) onToggle(); };
    audioBtn.onClick = [this]
    {
        auto* sel = new juce::AudioDeviceSelectorComponent (dm, 0, 8, 0, 8, false, false, false, false);
        sel->setSize (520, 420);
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (sel);
        o.dialogTitle = "Interfaz de audio";
        o.dialogBackgroundColour = panel;
        o.useNativeTitleBar = true;
        o.resizable = false;
        o.launchAsync();
    };
    refreshBtn.onClick = [this] { refreshDestinations(); };
    dest.onChange = [this] { midi.setDestination (dest.getText().upToFirstOccurrenceOf (" (virtual)", false, false)); props.setValue ("dest", dest.getText()); };
    outCh.onChange = [this] { engine.outChannel = juce::jmax (0, outCh.getSelectedItemIndex()); props.setValue ("outCh", outCh.getSelectedItemIndex()); };
    ltcOut.setToggleState (props.getBoolValue ("ltcOut", false), juce::dontSendNotification);
    engine.ltcOut = ltcOut.getToggleState();
    ltcOut.onClick = [this] { engine.ltcOut = ltcOut.getToggleState(); props.setValue ("ltcOut", ltcOut.getToggleState()); };
    dm.addChangeListener (this);
    refreshChannels();
    refreshDestinations();
}

OutputBar::~OutputBar() { dm.removeChangeListener (this); }

void OutputBar::fillChannels (juce::ComboBox& c, const juce::StringArray& names, const juce::BigInteger& active, int sel)
{
    c.clear (juce::dontSendNotification);
    int id = 1;
    for (int i = 0; i < names.size(); ++i)
        if (active[i]) c.addItem (juce::String (i + 1) + "  " + names[i], id++);
    if (c.getNumItems() == 0) c.addItem ("(sin canales)", 1);
    c.setSelectedItemIndex (juce::jlimit (0, c.getNumItems() - 1, sel), juce::dontSendNotification);
}

void OutputBar::refreshChannels()
{
    if (auto* dev = dm.getCurrentAudioDevice()) fillChannels (outCh, dev->getOutputChannelNames(), dev->getActiveOutputChannels(), props.getIntValue ("outCh", 0));
    else fillChannels (outCh, {}, {}, 0);
    engine.outChannel = juce::jmax (0, outCh.getSelectedItemIndex());
    if (auto xml = dm.createStateXml()) props.setValue ("audio", xml.get());
}

void OutputBar::refreshDestinations()
{
    const auto saved = props.getValue ("dest");
    dest.clear (juce::dontSendNotification);
    const auto names = midi.getDestinations();
    for (int i = 0; i < names.size(); ++i) dest.addItem (names[i], i + 1);
    dest.setSelectedItemIndex (juce::jmax (0, names.indexOf (saved)), juce::dontSendNotification);
    midi.setDestination (dest.getText().upToFirstOccurrenceOf (" (virtual)", false, false));
}

void OutputBar::refresh()
{
    outMeter.setLevel (engine.ltcOut.load() && engine.mode.load() != 0 ? engine.outLevel.load() : 0.0f);
    const auto t = "MTC: " + dest.getText() + (engine.ltcOut.load() ? "     LTC: " + outCh.getText() : juce::String ("     LTC por audio: no"));
    if (t != summary) { summary = t; if (collapsible) repaint(); }
}

void OutputBar::setCollapsible (bool c)
{
    collapsible = c;
    toggle.setVisible (c);
    for (juce::Component* k : { (juce::Component*) &audioBtn, (juce::Component*) &refreshBtn, (juce::Component*) &dest, (juce::Component*) &outCh,
                                (juce::Component*) &ltcOut, (juce::Component*) &outMeter }) k->setVisible (isOpen());
}

// Coloca los controles en tantas líneas como haga falta. Devuelve el alto.
int OutputBar::layout (int width, bool apply)
{
    int y = 0;
    if (collapsible)
    {
        if (apply) toggle.setBounds (0, 9, 96, 28);
        y = 44;
        if (! open) return y;
    }
    const int lineH = 60;
    int x = 0; bool any = false;
    auto place = [&] (int w) { if (any && x + w > width) { x = 0; y += lineH; } any = true; const juce::Rectangle<int> r (x, y + 30, juce::jmin (w, width), 32); x += w + 24; return r; };
    auto r1 = place (170);
    auto r2 = place (344);
    auto r3 = place (170);
    auto r4 = place (300);
    if (apply)
    {
        r4.setRight (width);
        audioBtn.setBounds (r1);
        refreshBtn.setBounds (r2.removeFromRight (106)); r2.removeFromRight (8);
        dest.setBounds (r2);
        ltcOut.setBounds (r3);
        outCh.setBounds (r4.removeFromLeft (juce::jmin (220, r4.getWidth() * 2 / 3))); r4.removeFromLeft (12);
        outMeter.setBounds (r4.withSizeKeepingCentre (r4.getWidth(), 12));
    }
    return y + 74;
}

int OutputBar::heightFor (int width) { return layout (width, false); }
void OutputBar::resized() { layout (getWidth(), true); }

void OutputBar::paint (juce::Graphics& g)
{
    g.setColour (line);
    g.fillRect (0, 0, getWidth(), 1);
    if (collapsible)
    {
        g.setColour (dim);
        g.setFont (sans (13.0f));
        g.drawText (summary, 108, 9, getWidth() - 108, 28, juce::Justification::centredLeft);
    }
    captionAbove (g, audioBtn, "Audio");
    captionAbove (g, dest, "Puerto MTC");
    captionAbove (g, outCh, "Canal de salida LTC");
}
} // namespace ltcapp
