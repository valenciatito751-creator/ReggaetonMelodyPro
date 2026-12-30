#pragma once
#include "Music.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace rmp
{
juce::MidiFile toMidiFile (const Clip&, double bpm, int timeSig);
bool saveMidi (const Clip&, const juce::File&, double bpm, int timeSig);
bool loadMidi (const juce::File&, Clip&, double beatsPerBar);
}
