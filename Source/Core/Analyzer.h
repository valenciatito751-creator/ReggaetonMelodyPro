#pragma once
#include "Music.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <functional>

namespace rmp
{
struct AnalysisResult
{
    double bpm = 0.0;
    int key = 0;
    Scale scale = Scale::major;
    float keyConfidence = 0.0f;
    juce::StringArray chords;   // uno por compás de 4/4
    Clip clip;
};
// polyphonic = false: melodía principal (una nota a la vez). true: hasta 4 voces (aproximado).
AnalysisResult analyzeAudio (const juce::AudioBuffer<float>&, double sampleRate, bool polyphonic,
                             const std::function<bool()>& shouldCancel = {});
}
