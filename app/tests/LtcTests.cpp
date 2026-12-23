// osc[AV]lab LTC — pruebas del motor (sin interfaz de audio)
#include <JuceHeader.h>
#include "../Source/Engine.h"
#include "../Source/SetList.h"
#include <cstdio>
#include <vector>

using namespace ltcapp;

struct Capture : MidiSink
{
    struct M { std::vector<uint8_t> d; uint64_t ns; uint32_t gen; };
    std::vector<M> msgs; uint32_t gen = 0;
    void push (const uint8_t* d, int len, uint64_t ns) override { msgs.push_back ({ std::vector<uint8_t> (d, d + len), ns, gen }); }
    void newGeneration() override { ++gen; }
};

static int failures = 0;
#define CHECK(c, ...) do { if (! (c)) { ++failures; std::printf ("  FALLO: " __VA_ARGS__); std::printf ("\n"); } } while (0)

static std::vector<float> encode (int rid, tc::Label start, double secs, double sr, double speed = 1.0)
{
    const auto& r = tc::rate (rid);
    std::vector<float> v ((size_t) (secs * sr));
    tc::LtcEncoder e;
    e.render (v.data(), (int) v.size(), (double) tc::labelToAbs (start, r), r.real / sr * speed, r, 0.4f);
    return v;
}

static void testRoundTrip (int rid, tc::Label start)
{
    const double sr = 48000; const auto& r = tc::rate (rid);
    auto v = encode (rid, start, 3.0, sr);
    tc::LtcDecoder d; d.prepare (sr);
    std::vector<tc::LtcFrame> fr;
    d.process (v.data(), (int) v.size(), 0, [&] (const tc::LtcFrame& f) { fr.push_back (f); });
    int bad = 0; int64_t prev = INT64_MIN;
    for (auto& f : fr) { const int64_t a = tc::labelToAbs (f.label, r); if (prev != INT64_MIN && tc::wrapDiff ((double) (a - prev), r) != 1) ++bad; prev = a; }
    const int expected = (int) (3.0 * r.real) - 1;
    std::printf ("[ida/vuelta %-8s] frames %d (esperado ~%d), saltos %d, primero %s\n", r.label, (int) fr.size(), expected,
                 bad, fr.empty() ? "-" : tc::format (fr[0].label, fr[0].df).c_str());
    CHECK (std::abs ((int) fr.size() - expected) <= 2, "frames decodificados");
    CHECK (bad == 0, "secuencia");
    CHECK (! fr.empty() && fr[0].df == r.df, "flag DF");
}

struct RunResult { double meanIv, sdIv, phaseMin, phaseMax, speed; int nQF, nFF, nSets; bool running; int state; };

static RunResult runEngine (int rid, tc::Label start, double secs, double speed, int gapStartMs = -1, int gapMs = 0, int fixedRate = -1)
{
    const double sr = 48000; const int B = 256;
    auto v = encode (rid, start, secs, sr, speed);
    if (gapStartMs >= 0)
        for (size_t i = (size_t) (gapStartMs * sr / 1000); i < (size_t) ((gapStartMs + gapMs) * sr / 1000) && i < v.size(); ++i) v[i] = 0;
    Capture cap; Engine e (cap);
    e.prepare (sr, B, 0);              // comp = 256 muestras
    e.mtcRate = fixedRate;
    e.setMode (0);
    const uint64_t base = 1000000000ull;
    for (size_t pos = 0; pos + B <= v.size(); pos += B)
    {
        const float* in[1] = { v.data() + pos };
        float o[B]; float* out[1] = { o };
        e.process (in, 1, out, 1, B, base + (uint64_t) ((double) pos / sr * 1e9));
    }
    RunResult rr {};
    std::vector<Capture::M> qf; int ff = 0;
    for (auto& m : cap.msgs) { if (m.d[0] == 0xF1) qf.push_back (m); else if (m.d[0] == 0xF0) ++ff; }
    rr.nQF = (int) qf.size(); rr.nFF = ff;
    // intervalos (sólo en la última generación, zona estable)
    std::vector<double> iv;
    for (size_t i = 1; i < qf.size(); ++i) if (qf[i].gen == qf[i - 1].gen) iv.push_back (((double) qf[i].ns - (double) qf[i - 1].ns) / 1e6);
    if (iv.size() > 40) iv = std::vector<double> (iv.begin() + 20, iv.end() - 4);
    double mean = 0; for (auto x : iv) mean += x; mean /= juce::jmax ((size_t) 1, iv.size());
    double sd = 0; for (auto x : iv) sd += (x - mean) * (x - mean); sd = std::sqrt (sd / juce::jmax ((size_t) 1, iv.size()));
    rr.meanIv = mean; rr.sdIv = sd;
    // fase: la pieza 0 del frame base F debe salir cuando empieza F (entrada) menos la compensación
    const auto& r = tc::rate (rid);
    const double startAbs = (double) tc::labelToAbs (start, r);
    rr.phaseMin = 1e9; rr.phaseMax = -1e9; rr.nSets = 0;
    int nib[8]; bool have[8] = {};
    for (size_t i = 0; i < qf.size(); ++i)
    {
        const int piece = qf[i].d[1] >> 4; nib[piece] = qf[i].d[1] & 15; have[piece] = true;
        if (piece == 0) for (int k = 1; k < 8; ++k) have[k] = false;
        if (piece == 7 && have[0])
        {
            tc::Label l { nib[6] | ((nib[7] & 1) << 4), nib[4] | (nib[5] << 4), nib[2] | (nib[3] << 4), nib[0] | (nib[1] << 4) };
            const double F = tc::wrapDiff ((double) tc::labelToAbs (l, r) - startAbs, r);
            const double inSample = F / (r.real * speed) * sr;          // inicio del frame en la entrada
            const double expectNs = (double) base + (inSample - B) / sr * 1e9;
            const double ph = ((double) qf[i - 7].ns - expectNs) / 1e6;
            if (++rr.nSets > 5 && i + 40 < qf.size()) { rr.phaseMin = juce::jmin (rr.phaseMin, ph); rr.phaseMax = juce::jmax (rr.phaseMax, ph); }
        }
    }
    rr.speed = e.speed.load(); rr.running = e.running.load(); rr.state = e.state.load();
    return rr;
}

static void testEngine (int rid, tc::Label start, double speed = 1.0)
{
    const auto& r = tc::rate (rid);
    auto rr = runEngine (rid, start, 4.0, speed);
    const double expIv = 1000.0 / (r.real * speed) / 4.0;
    std::printf ("[LTC->MTC %-8s x%.2f] QF %d, FF %d, intervalo %.4f ms (esperado %.4f) sd %.4f, fase [%.3f, %.3f] ms, velocidad %.4f\n",
                 r.label, speed, rr.nQF, rr.nFF, rr.meanIv, expIv, rr.sdIv, rr.phaseMin, rr.phaseMax, rr.speed);
    CHECK (rr.nFF == 1, "un solo Full Frame (sin relocates)");
    CHECK (std::abs (rr.meanIv - expIv) < 0.01, "intervalo QF");
    CHECK (rr.sdIv < 0.05, "jitter QF");
    CHECK (rr.phaseMin > -0.5 && rr.phaseMax < 0.5, "fase");
    CHECK (rr.nSets > 20, "sets completos de 8 QF");
}

static void testDropouts()
{
    auto a = runEngine (tc::R25, { 1, 0, 0, 0 }, 4.0, 1.0, 2000, 200);   // corte de 200 ms, freewheel 10 frames = 400 ms
    std::printf ("[corte 200 ms] FF %d, sigue %d\n", a.nFF, (int) a.running);
    CHECK (a.nFF == 1 && a.running, "freewheel tapa el corte corto");
    auto b = runEngine (tc::R25, { 1, 0, 0, 0 }, 4.0, 1.0, 2500, 1500);  // corte hasta el final
    std::printf ("[corte largo] parado %d, estado %d\n", (int) ! b.running, b.state);
    CHECK (! b.running && b.state == (int) State::SinSenal, "para tras el freewheel");
}

static void testGenerator()
{
    const double sr = 48000; const int B = 512;
    Capture cap; Engine e (cap);
    e.prepare (sr, B, 0);
    e.genRate = tc::R2997DF;
    e.genStart = tc::labelToAbs ({ 0, 9, 59, 0 }, tc::rate (tc::R2997DF));
    e.ltcOut = true; e.outChannel = 0;
    e.setMode (1);
    std::vector<float> outAll;
    for (int k = 0; k < 400; ++k)
    {
        if (k == 1) e.play();
        float o[B]; float* out[1] = { o };
        e.process (nullptr, 0, out, 1, B, 1000000000ull + (uint64_t) (k * B / sr * 1e9));
        outAll.insert (outAll.end(), o, o + B);
    }
    tc::LtcDecoder d; d.prepare (sr);
    std::vector<tc::LtcFrame> fr;
    d.process (outAll.data(), (int) outAll.size(), 0, [&] (const tc::LtcFrame& f) { fr.push_back (f); });
    int qf = 0; for (auto& m : cap.msgs) qf += m.d[0] == 0xF1;
    std::printf ("[generador 29.97 DF] QF %d, LTC por audio: %d frames, %s → %s\n", qf, (int) fr.size(),
                 fr.empty() ? "-" : tc::format (fr.front().label, true).c_str(), fr.empty() ? "-" : tc::format (fr.back().label, true).c_str());
    CHECK (fr.size() > 100, "LTC del generador decodificable");
    CHECK (! fr.empty() && fr.front().label.m == 9 && fr.back().label.m == 10, "cruza el minuto 10 en DF");
}

// ---------------------------------------------------------------- set list
struct SetRun
{
    Capture cap; Engine e { cap };
    std::vector<float> audio;
    double sr = 48000; int B = 512; int64_t pos = 0;
    static constexpr uint64_t base = 1000000000ull;
    SetRun() { e.prepare (sr, B, 0); e.ltcOut = true; e.outChannel = 0; }
    void run (double secs)
    {
        for (const auto end = pos + (int64_t) (secs * sr); pos < end; pos += B)
        {
            std::vector<float> o ((size_t) B); float* out[1] = { o.data() };
            e.process (nullptr, 0, out, 1, B, base + (uint64_t) ((double) pos / sr * 1e9));
            audio.insert (audio.end(), o.begin(), o.end());
        }
    }
    std::vector<tc::LtcFrame> decode()
    {
        tc::LtcDecoder d; d.prepare (sr);
        std::vector<tc::LtcFrame> fr;
        d.process (audio.data(), (int) audio.size(), 0, [&] (const tc::LtcFrame& f) { fr.push_back (f); });
        return fr;
    }
};

static void testSetList (int rid)
{
    const auto& r = tc::rate (rid);
    SetList set; set.rate = rid;
    auto add = [&set, rid] (tc::Label l, int secs, bool chain) { auto s = Song::create(); s.start = validLabel (l, rid); s.seconds = secs; s.chain = chain; set.songs.push_back (s); return s.uid; };
    const int a = add ({ 1, 0, 0, 0 }, 2, true), b = add ({ 5, 30, 10, 12 }, 2, false), c = add ({ 23, 59, 59, 0 }, 0, false);

    SetRun t; t.e.setCues (set.cues());
    t.e.launch (a);
    t.run (3.0);
    CHECK (t.e.activeUid.load() == b && t.e.launchCount.load() == 2, "encadena el segundo tema");
    t.run (2.0);
    CHECK (! t.e.running.load() && t.e.state.load() == (int) State::Fin, "para al final del segundo");
    const auto fr = t.decode();
    // el primer LTC del segundo tema debe caer exactamente donde termina el primero
    const double len = std::llround (2 * r.real) / r.real * t.sr;
    int nA = 0, nB = 0, other = 0; double firstB = -1;
    for (auto& f : fr)
    {
        if (f.label.h == 1) ++nA;
        else if (f.label.h == 5) { if (nB++ == 0) firstB = f.endSample - t.sr / r.real * (double) (tc::labelToAbs (f.label, r) - tc::labelToAbs (set.songs[1].start, r) + 1); }
        else ++other;
    }
    uint64_t lastNs = 0; for (auto& m : t.cap.msgs) if (m.d[0] == 0xF1) lastNs = m.ns;
    const double lastQf = (double) (lastNs - SetRun::base) / 1e9, end = 2 * len / t.sr;
    std::printf ("[set list %-8s] LTC tema 1: %d, tema 2: %d, otros %d; cambio en %.1f (esperado %.1f) muestras; último QF %.4f s, final %.4f s\n",
                 r.label, nA, nB, other, firstB, len, lastQf, end);
    CHECK (other == 0, "sin frames ajenos");
    CHECK (nA >= (int) (2 * r.real) - 2 && nB >= (int) (2 * r.real) - 2, "frames de los dos temas");
    CHECK (std::abs (firstB - len) < 4.0, "cambio de tema en su muestra");
    CHECK (lastQf < end && lastQf > end - 0.05, "ningún QF tras el final");

    // lanzar encima, cruzar medianoche, pausa, seguir y stop
    t.e.launch (c); t.run (2.0);
    auto l = tc::absToLabel ((int64_t) t.e.displayPos.load(), r);
    CHECK (t.e.running.load() && l.h == 0, "cruza la medianoche");
    t.e.launch (a); t.run (0.5);
    CHECK (t.e.activeUid.load() == a, "relanza con otro sonando");
    t.e.pause(); t.run (0.2); const double p0 = t.e.displayPos.load(); t.run (0.3);
    CHECK (t.e.displayPos.load() == p0 && t.e.state.load() == (int) State::Pausa, "pausa");
    t.e.play(); t.run (0.2);
    CHECK (t.e.running.load() && t.e.displayPos.load() > p0 && t.e.displayPos.load() < p0 + 0.3 * r.real, "sigue donde estaba");
    // alargar el tema que suena y quitarlo de la lista
    set.songs[0].seconds = 4; set.songs[0].chain = false; t.e.setCues (set.cues()); t.run (2.0);
    CHECK (t.e.running.load() && t.e.activeUid.load() == a, "cambio de duración en marcha");
    t.e.setCues ({}); t.run (3.0);
    CHECK (! t.e.running.load(), "tema borrado: para al final");
    t.e.setCues (set.cues()); t.e.launch (b); t.run (0.3); t.e.stop(); t.run (0.1);
    CHECK (! t.e.running.load() && (int64_t) t.e.displayPos.load() == tc::labelToAbs (set.songs[1].start, r), "stop vuelve al inicio del tema");
    t.e.setMode (0); t.run (0.1);
    CHECK (t.e.activeUid.load() == -1 && t.e.cueEnd.load() < 0, "volver a LTC por audio suelta el tema");
}

static void testPresets()
{
    const int before = failures;
    auto dir = juce::File::createTempFile ("presets");
    PresetLibrary lib (dir);
    juce::String err;
    auto p = Preset::createNew(); p.name = juce::String::fromUTF8 ("Festival «Ñ»"); p.set.rate = tc::R2997DF;
    auto s = Song::create(); s.name = "Intro"; s.start = validLabel ({ 1, 1, 0, 0 }, p.set.rate); s.seconds = 215; s.chain = true; p.set.songs.push_back (s);
    CHECK (s.start.f == 2, "drop frame: ;00 no existe en el minuto 1");
    CHECK (lib.save (p, err) && p.rev == 1, "guardar");
    CHECK (lib.save (p, err) && p.rev == 2, "rev sube");
    auto list = lib.scan();
    CHECK (list.size() == 1 && list[0].name == p.name && list[0].id == p.id, "biblioteca");
    Preset q;
    CHECK (PresetLibrary::load (list[0].file, q, err) && q.contentKey() == p.contentKey(), "ida y vuelta");
    CHECK (q.set.songs[0].start.f == 2 && q.set.songs[0].seconds == 215 && q.set.songs[0].chain, "datos del tema");

    // claves desconocidas y versiones futuras
    auto v = q.toVar(); v.getDynamicObject()->setProperty ("futuro", 7);
    v["datos"]["canciones"][0].getDynamicObject()->setProperty ("color", "rojo");
    CHECK (Preset::fromText (juce::JSON::toString (v), q, err), "leer con claves extra");
    CHECK ((int) q.toVar()["futuro"] == 7 && q.toVar()["datos"]["canciones"][0]["color"].toString() == "rojo", "conserva claves desconocidas");
    v.getDynamicObject()->setProperty ("esquema", 2);
    CHECK (! Preset::fromText (juce::JSON::toString (v), q, err) && err.contains ("nueva"), "rechaza un esquema futuro");
    CHECK (! Preset::fromText ("{", q, err) && ! Preset::fromText ("[1]", q, err) && ! Preset::fromText ("", q, err), "rechaza basura");

    // guardar como e importar el mismo: nunca pisa
    const auto oldId = p.id;
    CHECK (lib.saveAsNew (p, "Copia", err) && p.id != oldId && p.rev == 1 && p.toVar()["origen"]["id"].toString() == oldId, "guardar como");
    CHECK (lib.importFile (list[0].file, q, err) && q.id != oldId && lib.scan().size() == 3, "importar duplicado");
    // un id malicioso no puede salir de la carpeta
    auto evil = p.toVar(); evil.getDynamicObject()->setProperty ("id", "../../fuera");
    CHECK (Preset::fromText (juce::JSON::toString (evil), q, err) && ! q.id.contains ("."), "id saneado");
    dir.getChildFile ("roto.oscpreset").replaceWithText ("{ roto");
    int bad = 0; for (auto& e : lib.scan()) bad += e.error.isNotEmpty();
    CHECK (bad == 1, "un archivo roto se avisa y no molesta");

    SetList l;
    CHECK (l.suggestedStart().h == 1, "primer tema a la 01:00");
    auto x = Song::create(); x.start = { 1, 0, 0, 0 }; x.seconds = 300; auto y = Song::create(); y.start = { 1, 4, 0, 0 };
    auto z = Song::create(); z.start = { 2, 0, 0, 0 }; l.songs = { x, y, z };
    CHECK (l.overlapOf (0) == 1 && l.overlapOf (1) == 0 && l.overlapOf (2) == -1, "solapes");
    CHECK (l.suggestedStart().h == 3, "siguiente hora libre");
    dir.deleteRecursively();
    std::printf ("[presets] %s\n", failures == before ? "ok" : "con fallos");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    testRoundTrip (tc::R2398, { 0, 0, 0, 0 });
    testRoundTrip (tc::R24, { 23, 59, 58, 0 });
    testRoundTrip (tc::R25, { 1, 0, 0, 0 });
    testRoundTrip (tc::R2997DF, { 0, 9, 59, 0 });
    testRoundTrip (tc::R2997ND, { 10, 0, 0, 0 });
    testRoundTrip (tc::R30, { 0, 59, 58, 0 });
    testEngine (tc::R2398, { 0, 0, 0, 0 });
    testEngine (tc::R24, { 23, 59, 58, 0 });
    testEngine (tc::R25, { 1, 0, 0, 0 });
    testEngine (tc::R2997DF, { 0, 9, 59, 0 });
    testEngine (tc::R2997ND, { 10, 0, 0, 0 });
    testEngine (tc::R30, { 2, 0, 0, 0 });
    testEngine (tc::R25, { 1, 0, 0, 0 }, 1.03);   // varispeed
    testDropouts();
    testGenerator();
    for (int i = 0; i < tc::NumRates; ++i) testSetList (i);
    testPresets();
    std::printf (failures ? "\n%d FALLOS\n" : "\nTODO OK\n", failures);
    return failures ? 1 : 0;
}
