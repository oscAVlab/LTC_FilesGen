// Generador LTC — set list y presets
#include "SetList.h"

#ifndef OSCAVLAB_VERSION
 #define OSCAVLAB_VERSION "0"
#endif

namespace ltcapp
{
static const char* const rateKeys[tc::NumRates] = { "23.976", "24", "25", "29.97df", "29.97nd", "30" };

static juce::String now() { return juce::Time::getCurrentTime().toISO8601 (true); }

static juce::String validId (const juce::var& v)      // el id acaba en un nombre de archivo: sólo se acepta un uuid
{
    const auto s = v.toString();
    const bool ok = s.length() == 36 && s.containsOnly ("0123456789abcdefABCDEF-");
    return ok ? s.toLowerCase() : juce::Uuid().toDashedString();
}

static juce::DynamicObject::Ptr cloneOf (const juce::var& v)
{
    if (auto* o = v.getDynamicObject()) return juce::DynamicObject::Ptr (o->clone().release());
    return new juce::DynamicObject();
}

tc::Label validLabel (tc::Label l, int rateId)
{
    const auto& r = tc::rate (rateId);
    l = { juce::jlimit (0, 23, l.h), juce::jlimit (0, 59, l.m), juce::jlimit (0, 59, l.s), juce::jlimit (0, r.n - 1, l.f) };
    if (r.df && l.s == 0 && l.f < 2 && l.m % 10 != 0) l.f = 2;      // en drop frame ;00 y ;01 no existen ahí
    return l;
}

Song Song::create()
{
    static int counter = 0;
    Song s;
    s.uid = ++counter;
    s.id = juce::Uuid().toDashedString();
    return s;
}

// =====================================================================  SetList
void SetList::setRate (int newRate)
{
    rate = newRate;
    for (auto& s : songs) s.start = validLabel (s.start, rate);
}

static int64_t lengthFrames (const Song& s, int rate) { return (int64_t) std::llround (s.seconds * tc::rate (rate).real); }

std::vector<Cue> SetList::cues() const
{
    std::vector<Cue> v;
    for (auto& s : songs)
        v.push_back ({ s.uid, rate, tc::labelToAbs (validLabel (s.start, rate), tc::rate (rate)), lengthFrames (s, rate), s.chain });
    return v;
}

tc::Label SetList::suggestedStart() const
{
    int h = 0;
    for (auto& s : songs)
        h = juce::jmax (h, (s.start.h * 3600 + s.start.m * 60 + s.start.s + s.seconds) / 3600);
    for (int i = 1; i <= 24; ++i)
    {
        const int c = (h + i) % 24;
        bool used = false;
        for (auto& s : songs) used = used || s.start.h == c;
        if (! used) return { c, 0, 0, 0 };
    }
    return { 0, 0, 0, 0 };
}

int SetList::overlapOf (int index) const
{
    const auto c = cues();
    const auto& a = c[(size_t) index];
    const auto day = tc::dayFrames (tc::rate (rate));
    for (int i = 0; i < (int) c.size(); ++i)
    {
        if (i == index) continue;
        const auto& b = c[(size_t) i];
        const auto ahead = ((b.start - a.start) % day + day) % day;     // de a hacia b, dando la vuelta a medianoche
        const auto behind = (day - ahead) % day;
        if (ahead == 0 || ahead < a.length || behind < b.length) return i;
    }
    return -1;
}

int SetList::indexOfUid (int uid) const
{
    for (int i = 0; i < (int) songs.size(); ++i) if (songs[(size_t) i].uid == uid) return i;
    return -1;
}

// =====================================================================  Preset
Preset Preset::createNew()
{
    Preset p;
    p.id = juce::Uuid().toDashedString();
    p.name = "Set nuevo";
    return p;
}

static juce::String hms (int secs) { return juce::String::formatted ("%02d:%02d:%02d", secs / 3600, (secs / 60) % 60, secs % 60); }

static juce::var dataVar (const SetList& set, const juce::var& rawData)
{
    juce::Array<juce::var> songs;
    for (auto& s : set.songs)
    {
        auto o = cloneOf (s.raw);
        o->setProperty ("id", s.id);
        o->setProperty ("nombre", s.name);
        o->setProperty ("inicio", juce::String (tc::format (s.start, false)));
        o->setProperty ("duracion", s.seconds > 0 ? juce::var (hms (s.seconds)) : juce::var());
        o->setProperty ("alTerminar", s.chain ? "siguiente" : "parar");
        songs.add (juce::var (o.get()));
    }
    auto d = cloneOf (rawData);
    d->setProperty ("fps", rateKeys[set.rate]);
    d->setProperty ("canciones", songs);
    return juce::var (d.get());
}

juce::var Preset::toVar() const
{
    auto o = cloneOf (raw);
    auto keep = [&o] (const char* k, const juce::var& v) { if (! o->hasProperty (k)) o->setProperty (k, v); };
    o->setProperty ("formato", "oscavlab.preset");
    o->setProperty ("v", 1);
    o->setProperty ("id", id);
    o->setProperty ("app", "ltc");
    o->setProperty ("tipo", "setlist");
    o->setProperty ("esquema", 1);
    o->setProperty ("appVersion", OSCAVLAB_VERSION);
    o->setProperty ("nombre", name);
    o->setProperty ("rev", rev);
    keep ("creado", now());
    keep ("modificado", now());
    keep ("etiquetas", juce::Array<juce::var>());
    keep ("notas", "");
    keep ("origen", juce::var());
    o->setProperty ("datos", dataVar (set, raw["datos"]));
    return juce::var (o.get());
}

juce::String Preset::contentKey() const { return name + "\n" + juce::JSON::toString (dataVar (set, raw["datos"]), true); }

// "HH:MM:SS" o "HH:MM:SS:FF" (también con ; de drop frame)
static bool parseTime (const juce::var& v, int parts, int out[4])
{
    juce::StringArray t;
    t.addTokens (v.toString(), ":;", "");
    if (t.size() != parts) return false;
    for (int i = 0; i < parts; ++i)
    {
        if (t[i].isEmpty() || t[i].length() > 2 || ! t[i].containsOnly ("0123456789")) return false;
        out[i] = t[i].getIntValue();
    }
    return out[0] < 24 && out[1] < 60 && out[2] < 60;
}

bool Preset::fromText (const juce::String& json, Preset& out, juce::String& error)
{
    auto fail = [&error] (const char* m) { error = juce::String::fromUTF8 (m); return false; };
    const auto v = juce::JSON::parse (json);
    if (v.getDynamicObject() == nullptr || v["formato"].toString() != "oscavlab.preset") return fail ("No es un preset osc[AV]lab.");
    if (v["app"].toString() != "ltc" || v["tipo"].toString() != "setlist")              return fail ("Es un preset de otra app o de otro tipo.");
    if ((int) v["v"] > 1 || (int) v["esquema"] > 1)                                     return fail ("Está hecho con una versión más nueva de la app. Actualízala para abrirlo.");

    Preset p;
    p.raw = v;
    p.id = validId (v["id"]);
    p.name = v["nombre"].toString().substring (0, 80);
    p.rev = juce::jmax (0, (int) v["rev"]);

    const auto d = v["datos"];
    p.set.rate = -1;
    for (int i = 0; i < tc::NumRates; ++i) if (d["fps"].toString() == rateKeys[i]) p.set.rate = i;
    if (p.set.rate < 0) return fail ("El preset no tiene un frame rate válido.");

    const auto list = d["canciones"];
    if (! list.isArray()) return fail ("El preset no tiene lista de canciones.");
    if (list.size() > Engine::maxCues) return fail ("El preset tiene demasiadas canciones.");
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& j = list[i];
        auto s = Song::create();
        s.raw = j;
        s.id = validId (j["id"]);
        s.name = j["nombre"].toString().substring (0, 80);
        int t[4] = {};
        if (! parseTime (j["inicio"], 4, t)) return fail ("Una canción tiene una hora de inicio no válida.");
        s.start = validLabel ({ t[0], t[1], t[2], t[3] }, p.set.rate);
        if (! j["duracion"].isVoid())
        {
            if (! parseTime (j["duracion"], 3, t)) return fail ("Una canción tiene una duración no válida.");
            s.seconds = t[0] * 3600 + t[1] * 60 + t[2];
        }
        s.chain = j["alTerminar"].toString() == "siguiente";
        p.set.songs.push_back (std::move (s));
    }
    out = std::move (p);
    return true;
}

// =====================================================================  Biblioteca
juce::File PresetLibrary::defaultFolder()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("oscAVlab/Presets/ltc");
}

bool PresetLibrary::load (const juce::File& f, Preset& out, juce::String& error)
{
    if (! f.existsAsFile())            { error = "No se encuentra el archivo."; return false; }
    if (f.getSize() > 4 * 1024 * 1024) { error = "El archivo es demasiado grande."; return false; }
    return Preset::fromText (f.loadFileAsString(), out, error);
}

bool PresetLibrary::write (const juce::File& f, const Preset& p)
{
    // replaceWithText escribe en un temporal y lo renombra: nunca queda un preset a medias
    return f.getParentDirectory().createDirectory().wasOk() && f.replaceWithText (juce::JSON::toString (p.toVar()));
}

std::vector<PresetLibrary::Entry> PresetLibrary::scan() const
{
    std::vector<Entry> v;
    for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.oscpreset"))
    {
        Preset p; Entry e { f, {}, {}, {} };
        if (load (f, p, e.error)) { e.id = p.id; e.name = p.name; }
        else e.name = f.getFileNameWithoutExtension();
        v.push_back (e);
    }
    std::sort (v.begin(), v.end(), [] (const Entry& a, const Entry& b) { return a.name.compareNatural (b.name) < 0; });
    return v;
}

bool PresetLibrary::save (Preset& p, juce::String& error) const
{
    Preset n = p;
    ++n.rev;
    n.raw = juce::var (cloneOf (p.raw).get());
    n.raw.getDynamicObject()->setProperty ("modificado", now());
    if (! write (fileFor (n.id), n)) { error = "No se pudo guardar en " + dir.getFullPathName(); return false; }
    n.raw = n.toVar();
    p = n;
    return true;
}

bool PresetLibrary::saveAsNew (Preset& p, const juce::String& name, juce::String& error) const
{
    Preset n = p;
    n.raw = juce::var (cloneOf (p.raw).get());
    auto* o = n.raw.getDynamicObject();
    o->removeProperty ("creado");
    if (p.rev > 0)
    {
        auto* from = new juce::DynamicObject();
        from->setProperty ("id", p.id); from->setProperty ("rev", p.rev);
        o->setProperty ("origen", juce::var (from));
    }
    n.id = juce::Uuid().toDashedString();
    n.name = name;
    n.rev = 0;
    if (! save (n, error)) return false;
    p = n;
    return true;
}

bool PresetLibrary::importFile (const juce::File& f, Preset& out, juce::String& error) const
{
    Preset p;
    if (! load (f, p, error)) return false;
    if (fileFor (p.id).existsAsFile())       // ya está en la biblioteca: entra como copia, sin pisar la tuya
    {
        if (! saveAsNew (p, p.name + " (importado)", error)) return false;
    }
    else if (! write (fileFor (p.id), p)) { error = "No se pudo guardar en " + dir.getFullPathName(); return false; }
    out = p;
    return true;
}
} // namespace ltcapp
