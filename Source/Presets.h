#pragma once
#include "Core/MelodyGenerator.h"
#include "DSP/Effects.h"

namespace rmp
{
struct PresetFx { Fx fx; int preset; float amount; };
struct Preset
{
    const char* name;
    int category, type, scale, timeSig, key, complexity, octave;
    float bpm;
    int instrument;
    float attack, release, cutoff;
    std::vector<PresetFx> fx;
};
const std::vector<Preset>& factoryPresets();   // categorías = styleNames()
}
