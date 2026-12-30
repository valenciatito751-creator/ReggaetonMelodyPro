#pragma once
#include "../Core/Music.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

namespace rmp
{
enum class Fx { saturation, distortion, groove, pump, timeGate, halfTime, stutter, gate, filter, eq, pitch,
                chorus, flanger, phaser, delay, reverb, width, transient, compressor, count };
constexpr int numFx = (int) Fx::count;

struct FxSettings { bool on = false; float amount = 0.5f, p1 = 0.5f, p2 = 0.5f, p3 = 0.5f; int sync = 2; };
struct FxPreset { const char* name; float amount, p1, p2, p3; int sync; };
struct FxInfo
{
    const char* name;
    const char* p1; const char* p2; const char* p3;
    bool usesSync;
    std::array<FxPreset, 3> presets;
};
const FxInfo& fxInfo (int index);

inline juce::StringArray syncNames() { return { "1/32", "1/16", "1/8", "1/4", "1/2", "1 negra x4" }; }
inline double syncBeats (int i)
{
    static const double b[] = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
    return b[juce::jlimit (0, 5, i)];
}
// Curva 0..1 para la visualización de cada efecto (x = 0..1).
float fxCurve (int index, float x, const FxSettings&);

class Rack
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>&, const std::array<FxSettings, numFx>&, double ppq, double bpm);
private:
    struct Line
    {
        juce::AudioBuffer<float> buf; int w = 0;
        void prepare (int n) { buf.setSize (2, n); buf.clear(); w = 0; }
        void push (int ch, float v) { buf.setSample (ch, w, v); }
        void advance() { if (++w >= buf.getNumSamples()) w = 0; }
        float read (int ch, float delay) const
        {
            const int n = buf.getNumSamples();
            float p = (float) w - juce::jlimit (0.0f, (float) (n - 2), delay);
            while (p < 0) p += (float) n;
            const int i = (int) p; const float f = p - (float) i;
            return buf.getSample (ch, i % n) * (1 - f) + buf.getSample (ch, (i + 1) % n) * f;
        }
    };
    struct State
    {
        Line line;
        float z[2][4] {};
        float env[2] {};
        double phase = 0;
        float mix = 0;          // fundido al activar/desactivar
        bool clean = true;
    };
    void render (int fx, juce::AudioBuffer<float>&, const FxSettings&, double ppq, double bpm);

    double sr = 44100.0;
    std::array<State, numFx> st;
    juce::AudioBuffer<float> wet;
    juce::Reverb reverb;
    juce::dsp::Phaser<float> phaser;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 1> svf;
    juce::dsp::IIR::Filter<float> eqF[2][3];
    float eqCache[3] { -99, -99, -99 };
};
}
