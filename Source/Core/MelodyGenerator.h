#pragma once
#include "Music.h"

namespace rmp
{
struct GenSettings
{
    int type = 3;          // índice de melodyTypes()
    int style = 0;         // índice de styleNames()
    int key = 9;           // 0 = C
    Scale scale = Scale::minor;
    int timeSig = 0;       // 0 = 4/4, 1 = 3/4, 2 = 6/8
    int bars = 4;
    int octave = 5;
    int complexity = 3;    // 1..5
    int velocity = 100;    // 1..127
    double beatsPerBar() const { return timeSig == 0 ? 4.0 : 3.0; }
};

juce::StringArray melodyTypes();
juce::StringArray styleNames();
juce::StringArray timeSigNames();

// seed define la idea musical; variation > 0 conserva ritmo y armonía y cambia notas.
Clip generateMelody (const GenSettings&, juce::int64 seed, int variation = 0);
// Grado de la escala (0..6) de cada compás para una semilla dada.
std::vector<int> progressionFor (const GenSettings&, juce::int64 seed);
}
