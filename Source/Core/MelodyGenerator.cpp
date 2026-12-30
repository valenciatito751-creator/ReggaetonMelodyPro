#include "MelodyGenerator.h"

namespace rmp
{
juce::StringArray melodyTypes()
{
    return { "Intro LED", "Strings", "Kanki", "Lead", "Pluck", U ("Piano romántico"), "Arpegio", "Pad", "Synth",
             U ("Bajo reggaetón"), "808", U ("Contramelodía"), U ("Melodía dembow"), U ("Melodía comercial"),
             U ("Melodía romántica"), U ("Melodía oscura") };
}
juce::StringArray styleNames()
{
    return { U ("Reggaeton Clásico"), U ("Reggaeton Romántico"), "Dembow Dominicano", "Reggaeton Comercial",
             "Reggaeton Oscuro", "Intro LED", "Kanki Flow", "Strings Urbanos", U ("Piano Romántico"),
             "Bajo Pesado", "Dancehall Urbano", U ("Melodías Esmeraldeñas") };
}
juce::StringArray timeSigNames() { return { "4/4", "3/4", "6/8" }; }

namespace
{
    enum Type { intro, strings, kanki, lead, pluck, piano, arp, pad, synth, bass, b808, counter, dembow, commercial, romantic, dark };

    // Ritmos de un compás de 4/4 en semicorcheas ('x' = ataque, '-' = sostiene, '.' = silencio).
    std::vector<const char*> rhythmsFor (int type)
    {
        switch (type)
        {
            case intro:      return { "x--x--x-x--x--x-", "x-x--x--x-x--x--", "x--x--x---x-x-x-" };
            case strings:    return { "x-------x-------", "x-----x-----x---", "x-----------x---" };
            case kanki:      return { "x..x..x.x..x..x.", "x.x..x..x.x..x..", "xx.x..x.xx.x..x." };
            case piano:      return { "x--x--x-x---x---", "x---x-x-x--x--x-", "x--x--x-----x-x-" };
            case arp:        return { "x.x.x.x.x.x.x.x.", "x..x..x.x..x..x." };
            case pad:        return { "x---------------" };
            case bass:       return { "x..x..x.x..x..x.", "x--x--x-x--x--x-", "x.....x.x.....x." };
            case b808:       return { "x-----x-x-----x-", "x--x----x--x--x-", "x---------x--x--" };
            case counter:    return { "........x-x-x---", "....x---....x-x-", "......x-......x-" };
            case dembow:     return { "x..x..x.x..x..x.", "...x..x....x..x.", "x..xx.x.x..xx.x." };
            case commercial: return { "x-x-..x-x-x-....", "x..x..x-x-..x-..", "x-.x-.x-..x-x-.." };
            case romantic:   return { "x---x-x---x-x---", "x-----x-x---x-x-" };
            case dark:       return { "x-----x-----x---", "x--x------x-----", "x-.x-...x-.x-..." };
            default:         return { "x..x..x...x.x...", "x.x..x..x...x.x.", "..x..x..x.x..x..", "x--x--x-..x-x-.." };
        }
    }

    std::vector<std::vector<int>> progressions (int style, bool minorish)
    {
        if (! minorish) return { { 0,4,5,3 }, { 0,5,3,4 }, { 3,4,2,5 }, { 0,3,5,4 } };
        if (style == 4 || style == 9) return { { 0,0,5,4 }, { 0,1,0,6 }, { 0,5,0,4 } };
        if (style == 1 || style == 8) return { { 0,5,2,6 }, { 3,6,2,5 }, { 0,3,6,2 } };
        return { { 0,5,2,6 }, { 0,3,5,6 }, { 5,6,0,0 }, { 0,6,5,6 }, { 0,5,6,4 } };
    }

    bool isMinorish (Scale s) { return s != Scale::major && s != Scale::majorPenta; }
}

std::vector<int> progressionFor (const GenSettings& g, juce::int64 seed)
{
    juce::Random r (seed * 31 + 7);
    const auto list = progressions (g.style, isMinorish (g.scale));
    const auto& p = list[(size_t) r.nextInt ((int) list.size())];
    std::vector<int> out;
    for (int b = 0; b < g.bars; ++b) out.push_back (p[(size_t) b % p.size()]);
    return out;
}

Clip generateMelody (const GenSettings& g, juce::int64 seed, int variation)
{
    juce::Random r (seed), vr (seed * 7919 + variation);
    const int type = juce::jlimit (0, 15, g.type);
    const bool lowType = type == bass || type == b808;
    const int octave = lowType ? juce::jlimit (1, 3, g.octave - 3) : g.octave;
    const int root = 12 * (octave + 1) + g.key;
    // Las escalas pentatónicas no forman tríadas por terceras: la armonía usa su escala madre.
    const Scale harm = g.scale == Scale::minorPenta ? Scale::minor : g.scale == Scale::majorPenta ? Scale::major : g.scale;
    const auto prog = progressionFor (g, seed);

    Clip clip;
    clip.lengthBeats = g.bars * g.beatsPerBar();
    const int stepsPerBar = (int) (g.beatsPerBar() * 4);

    const auto bank = rhythmsFor (type);
    const juce::String rhythmA = bank[(size_t) r.nextInt ((int) bank.size())];
    const juce::String rhythmB = bank[(size_t) r.nextInt ((int) bank.size())];

    auto rhythmFor = [&] (int bar)
    {
        juce::String s = (bar % 4 == 3 ? rhythmB : rhythmA);
        if (g.timeSig == 2) s = bar % 4 == 3 ? "x-x-x-x--x--" : "x-x-xx-x-x-x"; // 6/8 (bambuco / currulao)
        return s.substring (0, stepsPerBar);
    };

    std::vector<int> motif;           // desplazamientos respecto al acorde, reutilizados (A A B A)
    auto motifValue = [&] (int i)
    {
        while ((int) motif.size() <= i)
        {
            static const int simple[] = { 0, 0, 2, 4, 2, 4 };
            static const int rich[]   = { 0, 2, 4, 1, 3, 5, 6, 7, -1, -3 };
            motif.push_back (r.nextInt (5) < g.complexity - 1 ? rich[r.nextInt (10)] : simple[r.nextInt (6)]);
        }
        return motif[(size_t) i];
    };

    auto add = [&] (int degree, double start, double len, int velOffset)
    {
        const int pitch = degreeToPitch (degree, root, harm);
        const float vel = (float) (g.velocity + velOffset + r.nextInt (9) - 4) / 127.0f;
        clip.notes.push_back ({ snapToScale (pitch, g.key, g.scale), start, len, juce::jlimit (0.05f, 1.0f, vel) });
    };

    for (int bar = 0; bar < g.bars; ++bar)
    {
        const double barStart = bar * g.beatsPerBar();
        const int chord = prog[(size_t) bar];
        const int chordDeg = chord > 3 ? chord - 7 : chord; // mantiene el registro compacto
        auto rhythm = rhythmFor (bar);

        // Complejidad: añade o quita ataques.
        if (type != pad && type != strings && g.timeSig != 2)
            for (int i = 1; i < rhythm.length(); ++i)
            {
                if (g.complexity >= 4 && rhythm[i] == '.' && i % 2 == 0 && r.nextInt (10) < g.complexity - 2)
                    rhythm = rhythm.substring (0, i) + "x" + rhythm.substring (i + 1);
                if (g.complexity <= 2 && rhythm[i] == 'x' && i % 4 != 0 && r.nextInt (10) < 6 - 2 * g.complexity)
                    rhythm = rhythm.substring (0, i) + "-" + rhythm.substring (i + 1);
            }

        int idx = 0;
        for (int i = 0; i < rhythm.length(); ++i)
        {
            if (rhythm[i] != 'x') continue;
            int len = 1;
            while (i + len < rhythm.length() && rhythm[i + len] == '-') ++len;
            const double start = barStart + i * 0.25;
            const double dur = len * 0.25 * (type == pluck || type == kanki || type == dembow ? 0.8 : 0.96);
            const int accent = i % 4 == 0 ? 8 : -4;

            if (type == pad || type == strings)
            {
                add (chordDeg, start, dur, -10);
                add (chordDeg + 2, start, dur, -14);
                add (chordDeg + 4, start, dur, -14);
                if (g.complexity >= 4) add (chordDeg + (type == pad ? 6 : 7), start, dur, -20);
            }
            else if (lowType)
            {
                int d = chordDeg;
                if (idx > 0 && r.nextInt (10) < g.complexity) d += r.nextBool() ? 4 : 7;
                add (d, start, dur, accent);
            }
            else if (type == arp)
            {
                static const int up[] = { 0, 2, 4, 7, 9, 7, 4, 2 };
                add (chordDeg + up[(idx + (int) (seed & 3)) % 8], start, 0.22 * (g.complexity >= 4 ? 1.0 : 1.8), accent);
            }
            else
            {
                int offset = motifValue (idx + (bar % 4 == 3 ? 8 : 0));
                if (i % 8 == 0) offset = (offset % 2 == 0 ? offset : offset - 1); // nota del acorde en tiempo fuerte
                if (type == counter) offset += 2;
                if (type == dark && offset > 4) offset -= 7;
                add (chordDeg + offset, start, dur, accent + (type == romantic || type == piano ? -12 : 0));
            }
            ++idx;
        }
        if (type == piano) // acordes de mano izquierda
            for (int d : { 0, 2, 4 }) add (chordDeg + d - 7, barStart, g.beatsPerBar() * 0.95, -28);
    }

    // Final resuelto en la última nota.
    if (! clip.notes.empty() && type != pad && type != strings && type != arp)
    {
        auto& last = clip.notes.back();
        const int d = pitchToDegree (last.pitch, root, harm);
        const int chord = prog.back() > 3 ? prog.back() - 7 : prog.back();
        int best = chord;
        for (int c : { chord, chord + 2, chord + 4, chord + 7 }) if (std::abs (c - d) < std::abs (best - d)) best = c;
        last.pitch = snapToScale (degreeToPitch (best, root, harm), g.key, g.scale);
    }

    if (variation > 0 && type != pad && type != strings)
    {
        int changed = 0;
        for (size_t i = 0; i < clip.notes.size(); ++i)
            if (vr.nextInt (100) < 30 || (changed == 0 && i + 1 == clip.notes.size() / 2))
            {
                const int step = (vr.nextBool() ? 1 : -1) * (1 + vr.nextInt (2));
                auto& n = clip.notes[i];
                n.pitch = degreeToPitch (pitchToDegree (n.pitch, 60 + g.key, g.scale) + step, 60 + g.key, g.scale);
                ++changed;
            }
    }
    clip.tidy();
    return clip;
}
}
