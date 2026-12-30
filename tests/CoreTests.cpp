#include "../Source/Core/MelodyGenerator.h"
#include "../Source/Core/Transforms.h"
#include "../Source/Core/Analyzer.h"
#include "../Source/Core/MidiIO.h"
#include "../Source/DSP/Effects.h"
#include "../Source/DSP/Synth.h"
#include <cstdio>
#include <set>

using namespace rmp;
static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
    if (! ok) ++failures;
}
static bool inScale (const Clip& c, int key, Scale s)
{
    for (auto& n : c.notes) if (snapToScale (n.pitch, key, s) != n.pitch) return false;
    return true;
}
static juce::AudioBuffer<float> renderClip (const Clip& c, double bpm, int inst)
{
    const double sr = 44100, spb = 60.0 / bpm * sr;
    juce::AudioBuffer<float> out (2, (int) (c.lengthBeats * spb));
    out.clear();
    Synth synth; synth.prepare (sr); synth.instrument = inst; synth.release = 0.0f;
    for (int pos = 0; pos < out.getNumSamples(); pos += 64)
    {
        const double a = pos / spb, b = (pos + 64) / spb;
        for (auto& n : c.notes) if (n.start + n.length >= a && n.start + n.length < b) synth.noteOff (n.pitch);
        for (auto& n : c.notes) if (n.start >= a && n.start < b) synth.noteOn (n.pitch, n.velocity);
        synth.render (out, pos, juce::jmin (64, out.getNumSamples() - pos));
    }
    return out;
}

int main()
{
    // Generador: todos los tipos, escalas y compases.
    bool all = true, scaled = true;
    for (int type = 0; type < melodyTypes().size(); ++type)
        for (int sc = 0; sc < 7; ++sc)
            for (int ts = 0; ts < 3; ++ts)
            {
                GenSettings g; g.type = type; g.scale = (Scale) sc; g.timeSig = ts; g.style = type % 12;
                const auto c = generateMelody (g, 100 + type, 1);
                all = all && ! c.notes.empty() && c.lengthBeats == g.bars * g.beatsPerBar();
                scaled = scaled && inScale (c, g.key, g.scale);
            }
    check (all, "generador: 16 tipos x 7 escalas x 3 compases producen notas");
    check (scaled, "generador: todas las notas pertenecen a la escala");

    GenSettings g;
    auto a = generateMelody (g, 5, 0), b = generateMelody (g, 5, 1);
    auto same = [] (const Clip& x, const Clip& y)
    {
        if (x.notes.size() != y.notes.size()) return false;
        for (size_t i = 0; i < x.notes.size(); ++i)
            if (x.notes[i].pitch != y.notes[i].pitch || x.notes[i].start != y.notes[i].start) return false;
        return true;
    };
    check (same (a, generateMelody (g, 5, 0)), "generador: misma semilla = misma melodia");
    check (! same (a, b), "generador: la variacion cambia la melodia");

    Context ctx;
    bool changed = true, valid = true;
    for (int i = 0; i < transformNames().size(); ++i)
    {
        const auto t = applyTransform (a, i, ctx, 11);
        changed = changed && ! t.notes.empty() && ! same (a, t);
        for (auto& n : t.notes) valid = valid && n.start >= 0 && n.start < t.lengthBeats && n.length > 0;
        if (! same (a, t)) continue;
        std::printf ("  sin cambios: %d\n", i);
    }
    check (changed, "transformaciones: las 11 modifican la melodia");
    check (valid, "transformaciones: notas validas");

    auto d = a; duplicatePattern (d);
    check (d.notes.size() == a.notes.size() * 2 && d.lengthBeats == a.lengthBeats * 2, "editor: duplicar");

    // MIDI ida y vuelta.
    auto file = juce::File::createTempFile (".mid");
    Clip loaded;
    const bool saved = saveMidi (a, file, 96, 0) && loadMidi (file, loaded, 4.0);
    check (saved && same (a, loaded), "MIDI: exportar y volver a importar conserva las notas");
    file.deleteFile();

    // Analisis de audio con una melodia conocida (Do mayor, 100 BPM).
    Clip known; known.lengthBeats = 16;
    const int seq[] = { 60,64,67,72,65,69,67,64, 62,65,67,71,72,67,64,60 };
    for (int i = 0; i < 16; ++i) known.notes.push_back ({ seq[i], (double) i, 0.8, 0.9f });
    const auto audio = renderClip (known, 100, 4);
    const auto res = analyzeAudio (audio, 44100, false);
    int hits = 0;
    for (auto& k : known.notes)
        for (auto& n : res.clip.notes)
            if (n.pitch == k.pitch && std::abs (n.start * 100.0 / res.bpm - k.start) < 0.35) { ++hits; break; }
    std::printf ("  BPM=%.1f tono=%s %s notas=%d aciertos=%d/16\n", res.bpm, noteNames()[res.key].toRawUTF8(),
                 res.scale == Scale::major ? "mayor" : "menor", (int) res.clip.notes.size(), hits);
    check (std::abs (res.bpm - 100) <= 2, "analisis: BPM");
    check (res.key == 0 && res.scale == Scale::major, "analisis: tonalidad Do mayor");
    check (hits >= 14, "analisis monofonico: al menos 14/16 notas");

    Clip chord; chord.lengthBeats = 8;
    for (int p : { 60, 64, 67 }) chord.notes.push_back ({ p, 0.0, 3.8, 0.8f });
    for (int p : { 57, 60, 64 }) chord.notes.push_back ({ p, 4.0, 3.8, 0.8f });
    const auto pr = analyzeAudio (renderClip (chord, 95, 4), 44100, true);
    std::set<int> found; for (auto& n : pr.clip.notes) found.insert (n.pitch);
    int chordHits = 0; for (int p : { 57, 60, 64, 67 }) chordHits += (int) found.count (p);
    std::printf ("  polifonico: %d/4 alturas, %d alturas detectadas en total\n", chordHits, (int) found.size());
    check (chordHits >= 3, "analisis polifonico: acordes simples");

    // Efectos: cada uno modifica el audio y la salida es estable.
    auto src = renderClip (a, 95, 0);
    for (int fx = 0; fx < numFx; ++fx)
    {
        Rack rack; rack.prepare (44100, 512);
        std::array<FxSettings, numFx> s {};
        const auto& pre = fxInfo (fx).presets[0];
        s[(size_t) fx] = { true, pre.amount, pre.p1, pre.p2, pre.p3, pre.sync };
        juce::AudioBuffer<float> out; out.makeCopyOf (src);
        rack.process (out, s, 0.0, 95);
        double diff = 0; bool finite = true; float peak = 0;
        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            const float v = out.getSample (0, i);
            finite = finite && std::isfinite (v);
            peak = juce::jmax (peak, std::abs (v));
            diff += std::abs (v - src.getSample (0, i)) + std::abs (out.getSample (1, i) - src.getSample (1, i));
        }
        check (finite && peak < 16.0f && diff / out.getNumSamples() > 1e-4,
               "efecto " + U (fxInfo (fx).name) + " (pico " + juce::String (peak, 2) + ")");
    }
    std::printf ("\n%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
