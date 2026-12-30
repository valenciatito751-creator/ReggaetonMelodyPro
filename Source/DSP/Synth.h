#pragma once
#include "../Core/Music.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace rmp
{
inline juce::StringArray instrumentNames()
{
    return { "Lead", "Pluck", "Kanki", "Strings", "Piano", "Pad", "Synth", "Bajo", "808", "Campana", "Marimba" };
}

// Sintetizador polifónico propio (no usa muestras).
class Synth
{
public:
    int instrument = 0;
    float attack = 0.0f, release = 0.3f, cutoff = 0.8f;

    void prepare (double sampleRate) { sr = sampleRate; allOff (true); }
    void noteOn (int note, float vel)
    {
        Voice* v = &voices[0];
        for (auto& c : voices)
        {
            if (! c.active) { v = &c; break; }
            if (c.age > v->age) v = &c;
        }
        *v = Voice();
        v->active = v->held = true;
        v->note = note; v->vel = vel; v->inst = instrument;
    }
    void noteOff (int note) { for (auto& v : voices) if (v.active && v.held && v.note == note) { v.held = false; break; } }
    void allOff (bool hard = false) { for (auto& v : voices) { v.held = false; if (hard) v.active = false; } }

    void render (juce::AudioBuffer<float>& b, int start, int num)
    {
        for (auto& v : voices)
        {
            if (! v.active) continue;
            const Patch p = patch (v.inst);
            const double f = 440.0 * std::pow (2.0, (v.note - 69) / 12.0);
            const float at = 1.0f / (float) (sr * (p.a + attack * 1.0f));
            const float decay = (float) std::exp (-1.0 / (sr * p.d));
            const float rel = (float) std::exp (-1.0 / (sr * (0.02 + release * p.r * 2.0)));
            const float pan = v.inst == 7 || v.inst == 8 ? 0.0f : (float) ((v.note % 5) - 2) * 0.08f;
            for (int i = start; i < start + num; ++i)
            {
                ++v.age;
                const double t = v.age / sr;
                if (v.held)
                {
                    if (! v.decaying) { v.env += at; if (v.env >= 1) { v.env = 1; v.decaying = true; } }
                    else v.env = p.s + (v.env - p.s) * decay;
                }
                else v.env *= rel;
                if (v.env < 0.0005f && (! v.held || v.decaying)) { v.active = false; break; }

                const double drop = v.inst == 8 ? 1.0 + 1.5 * std::exp (-t * 35.0) : 1.0;
                const double inc = f * drop / sr;
                v.ph[0] = wrap (v.ph[0] + inc);
                v.ph[1] = wrap (v.ph[1] + inc * p.detune);
                v.ph[2] = wrap (v.ph[2] + inc / p.detune);
                v.ph[3] = wrap (v.ph[3] + inc * p.ratio);
                float x = osc (v, p, (float) inc, (float) t);

                const float bright = juce::jlimit (0.01f, 1.0f, cutoff * p.bright * (p.filterEnv ? 0.25f + 0.75f * (float) std::exp (-t * 9.0) : 1.0f));
                const float k = juce::jmin (0.95f, (float) (juce::MathConstants<double>::twoPi * (f + 14000.0 * bright * bright) / sr));
                v.lp1 += k * (x - v.lp1);
                v.lp2 += k * (v.lp1 - v.lp2);
                const float out = v.lp2 * v.env * v.vel * p.gain;
                b.addSample (0, i, out * (1.0f - pan));
                b.addSample (1, i, out * (1.0f + pan));
            }
        }
    }
private:
    struct Patch { float a, d, s, r, bright, gain; double detune, ratio; bool filterEnv; };
    struct Voice
    {
        bool active = false, held = false, decaying = false;
        int note = 0, inst = 0; float vel = 0, env = 0, lp1 = 0, lp2 = 0; juce::int64 age = 0;
        double ph[4] { 0, 0.33, 0.66, 0 };
    };
    static Patch patch (int i)
    {
        static const Patch p[] = {
            { .005f, .4f,  .6f,  .4f, .8f, .22f, 1.006, 2.0, false },  // Lead
            { .002f, .18f, .0f,  .3f, .9f, .32f, 1.004, 2.0, true },   // Pluck
            { .002f, .22f, .05f, .3f, 1.f, .26f, 1.01,  2.0, true },   // Kanki
            { .18f,  .8f,  .8f,  1.f, .55f,.17f, 1.009, 2.0, false },  // Strings
            { .002f, .9f,  .0f,  .6f, .7f, .34f, 1.001, 1.0, false },  // Piano
            { .4f,   1.f,  .7f,  1.5f,.35f,.18f, 1.012, 2.0, false },  // Pad
            { .01f,  .5f,  .5f,  .5f, .65f,.2f,  1.008, 0.5, true },   // Synth
            { .004f, .5f,  .5f,  .2f, .25f,.38f, 1.002, 0.5, true },   // Bajo
            { .002f, 1.6f, .0f,  .4f, .5f, .5f,  1.0,   1.0, false },  // 808
            { .001f, 1.1f, .0f,  1.f, 1.f, .26f, 1.002, 3.5, false },  // Campana
            { .001f, .35f, .0f,  .4f, .8f, .42f, 1.0,   4.0, false } };// Marimba
        return p[juce::jlimit (0, 10, i)];
    }
    static double wrap (double x) { return x - std::floor (x); }
    static float saw (double ph, float inc)
    {
        float v = (float) (2.0 * ph - 1.0), t = (float) ph; // polyBLEP
        if (t < inc) { const float u = t / inc; v -= u + u - u * u - 1.0f; }
        else if (t > 1.0f - inc) { const float u = (t - 1.0f) / inc; v -= u * u + u + u + 1.0f; }
        return v;
    }
    static float sine (double ph) { return (float) std::sin (ph * juce::MathConstants<double>::twoPi); }
    static float osc (const Voice& v, const Patch&, float inc, float t)
    {
        switch (v.inst)
        {
            case 0:  return 0.6f * saw (v.ph[0], inc) + 0.4f * saw (v.ph[1], inc) + 0.15f * sine (v.ph[3]);
            case 1:  return 0.6f * saw (v.ph[0], inc) + 0.4f * (v.ph[1] < 0.5 ? 1.0f : -1.0f) * 0.6f;
            case 2:  return 0.5f * (v.ph[0] < 0.25 ? 1.0f : -0.33f) + 0.5f * saw (v.ph[1], inc) + 0.2f * sine (v.ph[3]);
            case 3:
            case 5:  return (saw (v.ph[0], inc) + saw (v.ph[1], inc) + saw (v.ph[2], inc)) / 2.2f;
            case 4:  return sine (v.ph[0] + 0.18 * std::exp (-t * 4.0f) * sine (v.ph[3])) + 0.3f * sine (v.ph[1] * 2.0) * std::exp (-t * 3.0f);
            case 6:  return 0.5f * (v.ph[0] < 0.5 ? 0.8f : -0.8f) + 0.5f * saw (v.ph[1], inc) + 0.3f * sine (v.ph[3]);
            case 7:  return 0.8f * sine (v.ph[0]) + 0.35f * saw (v.ph[1], inc) + 0.2f * sine (v.ph[3]);
            case 8:  return std::tanh (1.8f * sine (v.ph[0]));
            case 9:  return sine (v.ph[0] + 0.3 * std::exp (-t * 2.0f) * sine (v.ph[3]));
            default: return sine (v.ph[0]) + 0.35f * sine (v.ph[3]) * std::exp (-t * 30.0f);
        }
    }
    double sr = 44100.0;
    std::array<Voice, 32> voices;
};
}
