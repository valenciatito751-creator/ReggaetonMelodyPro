#include "Transforms.h"

namespace rmp
{
namespace
{
    std::vector<size_t> targets (const Clip& c)
    {
        std::vector<size_t> v;
        for (size_t i = 0; i < c.notes.size(); ++i) if (c.notes[i].selected) v.push_back (i);
        if (v.empty()) for (size_t i = 0; i < c.notes.size(); ++i) v.push_back (i);
        return v;
    }
    int shift (int pitch, int degrees, const Context& x)
    {
        return degreeToPitch (pitchToDegree (pitch, 60 + x.key, x.scale) + degrees, 60 + x.key, x.scale);
    }
    // Nota más grave de cada compás.
    std::vector<int> barRoots (const Clip& c, const Context& x)
    {
        const int bars = juce::jmax (1, (int) std::ceil (c.lengthBeats / x.beatsPerBar));
        std::vector<int> roots ((size_t) bars, -1);
        for (auto& n : c.notes)
        {
            auto& r = roots[(size_t) juce::jlimit (0, bars - 1, (int) (n.start / x.beatsPerBar))];
            if (r < 0 || n.pitch < r) r = n.pitch;
        }
        int prev = 60 + x.key;
        for (auto& r : roots) { if (r < 0) r = prev; prev = r; }
        return roots;
    }
    int averagePitch (const Clip& c)
    {
        if (c.notes.empty()) return 72;
        int s = 0; for (auto& n : c.notes) s += n.pitch;
        return s / (int) c.notes.size();
    }
}

void quantize (Clip& c, double grid)
{
    for (auto i : targets (c))
    {
        auto& n = c.notes[i];
        n.start = std::round (n.start / grid) * grid;
        n.length = juce::jmax (grid, std::round (n.length / grid) * grid);
    }
    c.tidy();
}
void humanize (Clip& c, juce::Random& r)
{
    for (auto i : targets (c))
    {
        auto& n = c.notes[i];
        n.start += (r.nextDouble() - 0.5) * 0.04;
        n.velocity += (r.nextFloat() - 0.5f) * 0.16f;
    }
    c.tidy();
}
void invert (Clip& c, const Context& x)
{
    const auto t = targets (c);
    if (t.empty()) return;
    const int axis = pitchToDegree (c.notes[t.front()].pitch, 60 + x.key, x.scale);
    for (auto i : t)
    {
        const int d = pitchToDegree (c.notes[i].pitch, 60 + x.key, x.scale);
        c.notes[i].pitch = degreeToPitch (2 * axis - d, 60 + x.key, x.scale);
    }
    c.tidy();
}
void duplicatePattern (Clip& c)
{
    if (c.lengthBeats * 2 > 256.0) return;
    const auto copy = c.notes;
    for (auto n : copy) { n.start += c.lengthBeats; c.notes.push_back (n); }
    c.lengthBeats *= 2;
    c.tidy();
}
void transpose (Clip& c, int semitones)
{
    for (auto i : targets (c)) c.notes[i].pitch += semitones;
    c.tidy();
}
void harmonize (Clip& c, const Context& x)
{
    for (auto i : targets (c))
    {
        auto n = c.notes[i];
        n.pitch = shift (n.pitch, 2, x); // tercera diatónica
        n.velocity *= 0.75f;
        c.notes.push_back (n);
    }
    c.tidy();
}
void makeChords (Clip& c, const Context& x)
{
    for (auto i : targets (c))
        for (int d : { 2, 4 })
        {
            auto n = c.notes[i];
            n.pitch = shift (n.pitch, d, x);
            n.velocity *= 0.8f;
            c.notes.push_back (n);
        }
    c.tidy();
}

juce::StringArray transformNames()
{
    return { U ("Crear variación"), U ("Más oscura"), U ("Más romántica"), U ("Más comercial"), "Agregar movimiento",
             "Crear arpegios", U ("Contramelodía"), "Cambiar ritmo", "Variar notas", "Generar intro", "Transformar bajo" };
}

Clip applyTransform (const Clip& src, int index, const Context& x, juce::int64 seed)
{
    Clip c = src;
    for (auto& n : c.notes) n.selected = false;
    if (c.notes.empty()) return c;
    juce::Random r (seed);

    switch (index)
    {
        case 0: // variación: conserva el primer compás y altera el resto
            for (auto& n : c.notes)
                if (n.start >= x.beatsPerBar * 0.999 && r.nextInt (100) < 35)
                    n.pitch = shift (n.pitch, r.nextBool() ? 1 : -1, x);
            if (c.notes.back().length > 0.5)
            {
                auto n = c.notes.back();
                c.notes.back().length = n.length * 0.5;
                n.start += n.length * 0.5; n.length *= 0.5; n.pitch = shift (n.pitch, -1, x);
                c.notes.push_back (n);
            }
            else c.notes.back().pitch = shift (c.notes.back().pitch, 2, x);
            break;
        case 1: // más oscura: modo frigio/menor, más grave y suave
            for (auto& n : c.notes)
            {
                const int pc = (n.pitch - x.key + 120) % 12;
                if (pc == 4 || pc == 9 || pc == 11 || pc == 2) n.pitch -= 1; // 3, 6, 7 y 2 descienden
                if (averagePitch (src) > 66) n.pitch -= 12;
                n.velocity *= 0.9f;
            }
            break;
        case 2: // romántica: legato, dinámica suave y terceras en notas largas
        {
            c.sort();
            for (size_t i = 0; i < c.notes.size(); ++i)
            {
                auto& n = c.notes[i];
                size_t j = i + 1;
                while (j < c.notes.size() && c.notes[j].start <= n.start + 0.01) ++j;
                const double next = j < c.notes.size() ? c.notes[j].start : c.lengthBeats;
                n.length = juce::jlimit (0.2, 2.0, next - n.start);
                n.velocity = n.velocity * 0.7f + 0.12f;
            }
            const auto copy = c.notes;
            for (auto n : copy)
                if (n.length >= 0.75) { n.pitch = shift (n.pitch, -2, x); n.velocity *= 0.7f; c.notes.push_back (n); }
            break;
        }
        case 3: // comercial: rejilla de corcheas y gancho repetido A A A B
        {
            quantize (c, 0.5);
            const double phrase = x.beatsPerBar;
            const auto base = c.notes;
            std::vector<Note> out;
            const int bars = (int) std::ceil (c.lengthBeats / phrase);
            for (int b = 0; b < bars; ++b)
                for (auto n : base)
                {
                    const bool last = bars > 1 && b == bars - 1;
                    const double offset = last ? (bars - 1) * phrase : 0.0;
                    if (n.start < offset || n.start >= offset + phrase) continue;
                    if (! last) n.start += b * phrase;
                    n.velocity = juce::jmin (1.0f, n.velocity * 1.05f);
                    out.push_back (n);
                }
            c.notes = out;
            break;
        }
        case 4: // movimiento: divide las notas largas en figuras 3-3-2
        {
            std::vector<Note> out;
            int split = 0;
            for (auto n : c.notes)
            {
                if (n.length < 0.7) { out.push_back (n); continue; }
                ++split;
                double t = 0.0; int k = 0;
                const double cell[] = { 0.75, 0.75, 0.5 };
                while (t < n.length - 0.1)
                {
                    auto m = n;
                    m.start = n.start + t;
                    m.length = juce::jmin (cell[k % 3], n.length - t) * 0.85;
                    if (k % 3 == 2) m.pitch = shift (n.pitch, 1, x);
                    out.push_back (m);
                    t += cell[k++ % 3];
                }
            }
            if (split == 0) // notas cortas: añade anticipaciones de semicorchea
                for (size_t i = 0; i < c.notes.size(); i += 2)
                {
                    auto m = c.notes[i];
                    if (m.start < 0.25) continue;
                    m.start -= 0.25; m.length = 0.2; m.velocity *= 0.65f; m.pitch = shift (m.pitch, -1, x);
                    out.push_back (m);
                }
            c.notes = out;
            break;
        }
        case 5: // arpegios sobre la raíz de cada compás
        {
            const auto roots = barRoots (src, x);
            const int order[] = { 0, 2, 4, 7, 4, 2, 4, 7 };
            const int up = averagePitch (src) - roots.front() > 7 ? 7 : 0;
            c.notes.clear();
            for (int k = 0; k * 0.5 < c.lengthBeats; ++k)
            {
                const int bar = juce::jmin ((int) roots.size() - 1, (int) (k * 0.5 / x.beatsPerBar));
                c.notes.push_back ({ shift (roots[(size_t) bar], order[k % 8] + up, x), k * 0.5, 0.42, k % 2 == 0 ? 0.8f : 0.65f });
            }
            break;
        }
        case 6: // contramelodía: responde en los huecos, en registro superior
        {
            const auto roots = barRoots (src, x);
            const int base = averagePitch (src) + 7;
            std::vector<Note> out;
            for (double t = 0.5; t < c.lengthBeats; t += 1.0)
            {
                bool busy = false;
                for (auto& n : src.notes) if (std::abs (n.start - t) < 0.2) busy = true;
                if (busy && std::fmod (t, x.beatsPerBar) < x.beatsPerBar - 1.0) continue;
                const int bar = juce::jmin ((int) roots.size() - 1, (int) (t / x.beatsPerBar));
                int p = roots[(size_t) bar];
                while (p < base - 6) p += 12;
                const int degrees[] = { 0, 2, 4 };
                out.push_back ({ shift (p, degrees[r.nextInt (3)], x), t, 0.45, 0.62f });
            }
            c.notes = out;
            break;
        }
        case 7: // cambiar ritmo: mismas alturas sobre otro patrón
        {
            const char* patterns[] = { "x..x..x.x..x..x.", "x.x..x..x.x..x..", "..x..x.x..x..x.x", "x...x.x...x.x..." };
            const juce::String p = patterns[r.nextInt (4)];
            c.sort();
            std::vector<double> onsets;
            for (double bar = 0; bar < c.lengthBeats; bar += x.beatsPerBar)
                for (int i = 0; i < (int) (x.beatsPerBar * 4); ++i)
                    if (p[i] == 'x') onsets.push_back (bar + i * 0.25);
            std::vector<Note> out;
            for (size_t i = 0; i < onsets.size(); ++i)
            {
                auto n = src.notes[i % src.notes.size()];
                n.selected = false;
                n.start = onsets[i];
                n.length = 0.9 * ((i + 1 < onsets.size() ? onsets[i + 1] : c.lengthBeats) - onsets[i]);
                out.push_back (n);
            }
            c.notes = out;
            break;
        }
        case 8: // variar notas
            for (auto& n : c.notes)
                if (r.nextInt (100) < 45) n.pitch = shift (n.pitch, (r.nextBool() ? 1 : -1) * (1 + r.nextInt (2)), x);
            break;
        case 9: // intro: aparece gradualmente
        {
            std::vector<Note> out;
            for (auto n : c.notes)
            {
                const double pos = n.start / c.lengthBeats;
                if (pos < 0.25 && std::fmod (n.start, 1.0) > 0.01) continue;
                if (pos < 0.5 && std::fmod (n.start, 0.5) > 0.01) continue;
                n.velocity *= (float) (0.55 + 0.45 * pos);
                out.push_back (n);
            }
            for (int i = 0; i < 4; ++i) // redoble final
                out.push_back ({ shift (c.notes.back().pitch, i, x), c.lengthBeats - 1.0 + i * 0.25, 0.2, 0.6f + 0.1f * (float) i });
            c.notes = out;
            break;
        }
        case 10: // bajo 3-3-2 con las raíces
        {
            const auto roots = barRoots (src, x);
            c.notes.clear();
            const double hits[] = { 0.0, 0.75, 1.5, 2.0, 2.75, 3.5 };
            for (size_t b = 0; b < roots.size(); ++b)
            {
                const int p = 36 + roots[b] % 12;
                for (int i = 0; i < 6; ++i)
                    if (hits[i] < x.beatsPerBar)
                        c.notes.push_back ({ p + (i == 5 && r.nextBool() ? 12 : 0), (double) b * x.beatsPerBar + hits[i], 0.45, i % 3 == 0 ? 0.95f : 0.75f });
            }
            break;
        }
        default: break;
    }
    c.tidy();
    return c;
}
}
