#pragma once
#include "Music.h"

namespace rmp
{
// Operaciones de edición: actúan sobre las notas seleccionadas, o sobre todas si no hay selección.
struct Context { int key = 9; Scale scale = Scale::minor; double beatsPerBar = 4.0; };

void quantize (Clip&, double grid);
void humanize (Clip&, juce::Random&);
void invert (Clip&, const Context&);
void duplicatePattern (Clip&);
void transpose (Clip&, int semitones);
void harmonize (Clip&, const Context&);
void makeChords (Clip&, const Context&);

// Transformaciones automáticas.
juce::StringArray transformNames();
Clip applyTransform (const Clip&, int index, const Context&, juce::int64 seed);
}
