#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace rmp
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

// Tiempos en negras (quarter notes).
struct Note
{
    int pitch = 60;
    double start = 0.0, length = 0.5;
    float velocity = 0.8f;
    bool selected = false;
};

struct Clip
{
    std::vector<Note> notes;
    double lengthBeats = 16.0;

    void sort()
    {
        std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b)
        { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    }
    // Recorta lo que quede fuera y evita notas solapadas en la misma altura.
    void tidy()
    {
        for (auto& n : notes)
        {
            n.pitch = juce::jlimit (0, 127, n.pitch);
            n.start = juce::jmax (0.0, n.start);
            n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity);
        }
        sort();
        for (size_t i = 0; i < notes.size(); ++i)
            for (size_t j = i + 1; j < notes.size(); ++j)
                if (notes[j].pitch == notes[i].pitch)
                {
                    notes[i].length = juce::jmin (notes[i].length, notes[j].start - notes[i].start);
                    break;
                }
        notes.erase (std::remove_if (notes.begin(), notes.end(), [this] (const Note& n)
        { return n.length < 0.03 || n.start >= lengthBeats; }), notes.end());
        for (auto& n : notes) n.length = juce::jmin (n.length, lengthBeats - n.start);
    }
};

inline const juce::StringArray& noteNames()
{
    static const juce::StringArray n { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    return n;
}
inline juce::String noteName (int p) { return noteNames()[p % 12] + juce::String (p / 12 - 1); }

enum class Scale { major, minor, harmonicMinor, dorian, phrygian, minorPenta, majorPenta };
inline juce::StringArray scaleNames()
{
    return { "Mayor", "Menor", U ("Menor armónica"), U ("Dórica"), "Frigia", U ("Pentatónica menor"), U ("Pentatónica mayor") };
}
inline std::vector<int> scaleSteps (Scale s)
{
    switch (s)
    {
        case Scale::major:         return { 0,2,4,5,7,9,11 };
        case Scale::minor:         return { 0,2,3,5,7,8,10 };
        case Scale::harmonicMinor: return { 0,2,3,5,7,8,11 };
        case Scale::dorian:        return { 0,2,3,5,7,9,10 };
        case Scale::phrygian:      return { 0,1,3,5,7,8,10 };
        case Scale::minorPenta:    return { 0,3,5,7,10 };
        case Scale::majorPenta:    return { 0,2,4,7,9 };
    }
    return { 0,2,4,5,7,9,11 };
}
// Grado de escala (puede ser negativo o >7) -> nota MIDI.
inline int degreeToPitch (int degree, int rootPitch, Scale s)
{
    const auto st = scaleSteps (s);
    const int size = (int) st.size();
    const int oct = degree >= 0 ? degree / size : -((-degree + size - 1) / size);
    return rootPitch + 12 * oct + st[(size_t) (degree - oct * size)];
}
inline int pitchToDegree (int pitch, int rootPitch, Scale s)
{
    const int size = (int) scaleSteps (s).size();
    int best = 0, bestDist = 1000;
    for (int d = -6 * size; d <= 6 * size; ++d)
    {
        const int dist = std::abs (degreeToPitch (d, rootPitch, s) - pitch);
        if (dist < bestDist) { bestDist = dist; best = d; }
    }
    return best;
}
inline int snapToScale (int pitch, int key, Scale s)
{
    return degreeToPitch (pitchToDegree (pitch, 60 + key, s), 60 + key, s);
}
}
