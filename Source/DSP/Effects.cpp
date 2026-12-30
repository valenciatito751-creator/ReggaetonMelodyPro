#include "Effects.h"

namespace rmp
{
const FxInfo& fxInfo (int index)
{
    static const std::array<FxInfo, numFx> info {{
        { "Saturación", "Tono", "Asimetría", "Salida", false, {{ { "Calidez", .35f,.6f,.2f,.5f,2 }, { "Cinta", .55f,.45f,.35f,.5f,2 }, { "Caliente", .8f,.7f,.5f,.45f,2 } }} },
        { "Distorsión", "Tono", "Dureza", "Salida", false, {{ { "Crunch", .35f,.6f,.3f,.5f,2 }, { "808 sucio", .55f,.35f,.6f,.5f,2 }, { "Extrema", .9f,.6f,.9f,.4f,2 } }} },
        { "GrooveBeat", "Swing", "Patrón", "Suavidad", true, {{ { "Dembow", .7f,.2f,0,.3f,1 }, { "Perreo", .8f,.4f,.5f,.2f,1 }, { "Rebote", .6f,.7f,1,.4f,1 } }} },
        { "Sidechain Pump", "Liberación", "Curva", "Retraso", true, {{ { "Club", .75f,.6f,.5f,0,3 }, { "Suave", .45f,.8f,.3f,0,3 }, { "Doble", .7f,.5f,.6f,0,2 } }} },
        { "Time Gate (tiempo/volumen)", "Patrón", "Suavidad", "Ciclo", true, {{ { "Reversa", 1,0,.3f,.5f,3 }, { "Freno de cinta", 1,.34f,.3f,.5f,3 }, { "Scratch", 1,.67f,.3f,.5f,2 } }} },
        { "Half Time", "Ciclo", "Suavidad", "Tono", true, {{ { "Completo", 1,.5f,.3f,1,4 }, { "Mezcla 50", .5f,.5f,.4f,1,3 }, { "Oscuro", 1,.5f,.4f,.3f,4 } }} },
        { "Stutter", "Ciclo", "Suavidad", "Caída", true, {{ { "Semicorchea", 1,.33f,.2f,0,1 }, { "Redoble", 1,0,.2f,.3f,0 }, { "Corchea", .8f,.66f,.3f,.2f,2 } }} },
        { "Gate", "Apertura", "Suavidad", "Patrón", true, {{ { "Trance", 1,.5f,.2f,0,1 }, { "Urbano 3-3-2", .9f,.6f,.3f,.5f,1 }, { "Suave", .6f,.7f,.7f,0,2 } }} },
        { "Filtro", "Resonancia", "Tipo LP/BP/HP", "Barrido", true, {{ { "Paso bajo", .5f,.2f,0,0,3 }, { "Teléfono", .5f,.5f,.5f,0,3 }, { "Barrido LFO", .5f,.6f,0,.8f,5 } }} },
        { "EQ", "Graves", "Medios", "Agudos", false, {{ { "Sonrisa", 1,.7f,.4f,.7f,2 }, { "Presencia", 1,.45f,.65f,.6f,2 }, { "Cálido", 1,.65f,.5f,.35f,2 } }} },
        { "Pitch Shifter", "Semitonos", "Ventana", "Fino", false, {{ { "Octava +", .5f,1,.5f,.5f,2 }, { "Octava -", .5f,0,.5f,.5f,2 }, { "Quinta", .4f,.792f,.5f,.5f,2 } }} },
        { "Chorus", "Velocidad", "Profundidad", "Retardo", false, {{ { "Ancho", .5f,.25f,.5f,.5f,2 }, { "Ensemble", .7f,.4f,.7f,.6f,2 }, { "Sutil", .3f,.15f,.3f,.4f,2 } }} },
        { "Flanger", "Velocidad", "Profundidad", "Realimentación", true, {{ { "Jet", .5f,0,.8f,.75f,5 }, { "Suave", .4f,0,.4f,.3f,5 }, { "Metálico", .6f,0,.2f,.9f,4 } }} },
        { "Phaser", "Velocidad", "Profundidad", "Realimentación", true, {{ { "Clásico", .5f,.5f,.6f,.4f,5 }, { "Lento", .6f,.5f,.8f,.6f,5 }, { "Rápido", .4f,.5f,.5f,.3f,3 } }} },
        { "Delay", "Realimentación", "Tono", "Ping-pong", true, {{ { "Corchea", .3f,.4f,.6f,0,2 }, { "Ping-pong", .35f,.5f,.6f,1,2 }, { "Eco largo", .4f,.65f,.4f,1,3 } }} },
        { "Reverb", "Tamaño", "Damping", "Anchura", false, {{ { "Sala", .25f,.35f,.5f,.8f,2 }, { "Plate", .35f,.55f,.3f,1,2 }, { "Catedral", .5f,.9f,.4f,1,2 } }} },
        { "Stereo Width", "Anchura", "Haas", "Salida", false, {{ { "Amplio", 1,.75f,.3f,.5f,2 }, { "Mono", 1,0,0,.5f,2 }, { "Enorme", 1,1,.6f,.5f,2 } }} },
        { "Transient Shaper", "Ataque", "Sustain", "Salida", false, {{ { "Pegada", 1,.8f,.5f,.5f,2 }, { "Cuerpo", 1,.5f,.75f,.5f,2 }, { "Suavizar", 1,.25f,.55f,.5f,2 } }} },
        { "Compresor", "Ataque", "Release", "Ganancia", false, {{ { "Pegamento", .35f,.3f,.4f,.3f,2 }, { "Firme", .6f,.15f,.3f,.45f,2 }, { "Aplastar", .85f,.05f,.2f,.6f,2 } }} }
    }};
    return info[(size_t) juce::jlimit (0, numFx - 1, index)];
}

namespace
{
    float frac (double x) { return (float) (x - std::floor (x)); }

    float shape (int fx, float x, const FxSettings& s)
    {
        if (fx == (int) Fx::saturation)
        {
            const float g = 1.0f + s.amount * 6.0f, bias = s.p2 * 0.3f;
            return (std::tanh (g * x + bias) - std::tanh (bias)) / std::tanh (g);
        }
        const float g = 1.0f + s.amount * 30.0f, v = g * x;
        const float soft = std::atan (v) * 0.6366f, hard = juce::jlimit (-1.0f, 1.0f, v);
        return (soft + (hard - soft) * s.p2) * (1.0f - 0.45f * s.amount);
    }

    // Ganancia rítmica en función de la posición (en negras).
    float rhythmGain (int fx, double beats, const FxSettings& s)
    {
        const double div = syncBeats (s.sync);
        if (fx == (int) Fx::pump)
        {
            const float ph = frac (beats / div - s.p3 * 0.25);
            const float rel = 0.15f + 0.85f * s.p1;
            const float up = std::pow (juce::jmin (1.0f, ph / rel), 0.5f + 3.0f * s.p2);
            const float declick = juce::jmin (1.0f, (1.0f - ph) * 60.0f);
            return 1.0f - s.amount * (1.0f - up * declick);
        }
        if (fx == (int) Fx::gate)
        {
            const float ph = frac (beats / div);
            bool open = true;
            if (s.p3 > 0.25f) { const int step = (int) std::floor (beats / div) & 7; open = step == 0 || step == 3 || step == 6 || (s.p3 > 0.75f && step == 4); }
            const float width = 0.1f + 0.85f * s.p1, edge = 0.005f + 0.3f * s.p2 * width;
            float g = open ? juce::jlimit (0.0f, 1.0f, juce::jmin (ph / edge, (width - ph) / edge)) : 0.0f;
            return 1.0f - s.amount * (1.0f - g);
        }
        // GrooveBeat: acentos por semicorchea con swing.
        static const float patterns[3][16] = {
            { 1,.25f,.3f,.85f, .5f,.25f,.9f,.3f, 1,.25f,.3f,.85f, .5f,.25f,.9f,.3f },
            { 1,.4f,.2f,.9f, .3f,.2f,1,.4f, .6f,.3f,.9f,.2f, 1,.3f,.7f,.5f },
            { .4f,.6f,1,.5f, .4f,.6f,1,.5f, .4f,.6f,1,.5f, .4f,.8f,1,.8f } };
        const double step = div * 0.5 > 0.2 ? div : 0.25;
        double pos = beats / step;
        const double pair = std::floor (pos / 2.0) * 2.0;
        const double swing = s.p1 * 0.6;
        const double local = pos - pair;
        const int idx = ((int) pair + (local >= 1.0 + swing ? 1 : 0)) & 15;
        const float ph = (float) (local >= 1.0 + swing ? (local - 1.0 - swing) / (1.0 - swing) : local / (1.0 + swing));
        const int p = juce::jlimit (0, 2, (int) (s.p2 * 2.99f));
        const float target = patterns[p][idx];
        const float before = patterns[p][(idx + 15) & 15];
        const float t = juce::jmin (1.0f, ph / (0.03f + 0.4f * s.p3));
        return 1.0f - s.amount * (1.0f - (before + (target - before) * t));
    }

    // Desplazamiento de lectura (en negras hacia atrás) para efectos de tiempo.
    double timeOffset (int fx, double beats, const FxSettings& s, double& cyclePos, double& cycleLen)
    {
        if (fx == (int) Fx::halfTime)
        {
            cycleLen = juce::jmax (1.0, syncBeats (s.sync));
            cyclePos = beats - std::floor (beats / cycleLen) * cycleLen;
            return cyclePos * 0.5;
        }
        if (fx == (int) Fx::stutter)
        {
            cycleLen = 1.0 + std::floor (s.p1 * 3.0f);
            cyclePos = beats - std::floor (beats / cycleLen) * cycleLen;
            const double slice = juce::jmin (cycleLen, syncBeats (s.sync));
            return std::floor (cyclePos / slice) * slice;
        }
        cycleLen = syncBeats (s.sync) * (s.p3 > 0.75f ? 2.0 : 1.0);
        cyclePos = beats - std::floor (beats / cycleLen) * cycleLen;
        const double ph = cyclePos / cycleLen;
        if (s.p1 < 0.25f) return ph > 0.5 ? (cyclePos - cycleLen * 0.5) * 2.0 : 0.0;           // reversa
        if (s.p1 < 0.6f)  return ph > 0.5 ? cycleLen * 0.5 * std::pow ((ph - 0.5) * 2.0, 2.0) * 0.5 : 0.0; // freno
        return ph > 0.5 ? std::abs (std::sin (ph * juce::MathConstants<double>::pi * 6.0)) * cycleLen * 0.12 : 0.0; // scratch
    }
}

float fxCurve (int fx, float x, const FxSettings& s)
{
    const auto f = (Fx) fx;
    if (f == Fx::saturation || f == Fx::distortion) return juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * shape (fx, x * 2 - 1, s));
    if (f == Fx::pump || f == Fx::gate || f == Fx::groove) return rhythmGain (fx, x * 4.0, s);
    if (f == Fx::halfTime || f == Fx::stutter || f == Fx::timeGate)
    {
        double pos = 0, len = 4;
        const double off = timeOffset (fx, x * 4.0, s, pos, len);
        return juce::jlimit (0.0f, 1.0f, (float) ((x * 4.0 - off) / 4.0));
    }
    if (f == Fx::filter)
    {
        const float fc = 1.0f - s.amount * 0.85f, d = (x - fc) * 14.0f;
        const float lp = 1.0f / (1.0f + std::exp (d * 1.5f)), peak = s.p1 * 0.4f * std::exp (-d * d * 0.5f);
        const float base = s.p2 < 0.33f ? lp : s.p2 < 0.66f ? std::exp (-d * d * 0.15f) : 1.0f - lp;
        return juce::jlimit (0.0f, 1.0f, base * 0.65f + peak);
    }
    if (f == Fx::eq)
    {
        auto bump = [x] (float c) { return std::exp (-std::pow ((x - c) * 5.0f, 2.0f)); };
        return juce::jlimit (0.0f, 1.0f, 0.5f + s.amount * ((s.p1 - .5f) * bump (.12f) + (s.p2 - .5f) * bump (.5f) + (s.p3 - .5f) * bump (.88f)));
    }
    if (f == Fx::delay) { const float n = x * 6.0f; return frac (n) < 0.12f ? std::pow (0.2f + s.p1 * 0.7f, std::floor (n)) : 0.02f; }
    if (f == Fx::reverb) return std::exp (-x * (6.0f - 5.0f * s.p1)) * (0.75f + 0.25f * std::sin (x * 160.0f));
    if (f == Fx::chorus || f == Fx::flanger || f == Fx::phaser)
        return 0.5f + 0.45f * s.p2 * std::sin (x * juce::MathConstants<float>::twoPi * (1.0f + 4.0f * s.p1));
    if (f == Fx::pitch) return 0.5f + 0.4f * std::sin (x * juce::MathConstants<float>::twoPi * 3.0f * std::pow (2.0f, s.p1 * 2 - 1));
    if (f == Fx::width) return std::abs (x - 0.5f) < s.p1 * 0.5f ? 0.8f : 0.08f;
    if (f == Fx::transient) return x < 0.08f ? s.p1 : juce::jlimit (0.0f, 1.0f, s.p2 * std::exp (-x * 1.5f));
    const float th = 1.0f - 0.75f * s.amount;                     // compresor
    return x < th ? x : th + (x - th) * 0.25f;
}

void Rack::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    wet.setSize (2, juce::jmax (maxBlock, 32));
    for (auto& s : st) s.line.prepare (2);
    for (auto f : { Fx::timeGate, Fx::halfTime, Fx::stutter }) st[(size_t) f].line.prepare ((int) (sr * 12.0));
    st[(size_t) Fx::delay].line.prepare ((int) (sr * 6.0));
    for (auto f : { Fx::chorus, Fx::flanger, Fx::pitch, Fx::width }) st[(size_t) f].line.prepare ((int) (sr * 0.5));
    reverb.setSampleRate (sr);
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) wet.getNumSamples(), 2 };
    phaser.prepare (spec);
    svf[0].prepare (spec);
    eqCache[0] = -99;
    reset();
}

void Rack::reset()
{
    for (auto& s : st)
    {
        s.line.buf.clear(); s.phase = 0; s.env[0] = s.env[1] = 0; s.mix = 0; s.clean = true;
        for (auto& c : s.z) for (auto& v : c) v = 0;
    }
    reverb.reset(); phaser.reset(); svf[0].reset();
    for (auto& c : eqF) for (auto& f : c) f.reset();
}

void Rack::process (juce::AudioBuffer<float>& io, const std::array<FxSettings, numFx>& settings, double ppq, double bpm)
{
    const int total = io.getNumSamples();
    for (int offset = 0; offset < total; offset += wet.getNumSamples())
    {
        const int n = juce::jmin (wet.getNumSamples(), total - offset);
        float* ptr[2] = { io.getWritePointer (0, offset), io.getWritePointer (1, offset) };
        juce::AudioBuffer<float> block (ptr, 2, n);
        const double blockPpq = ppq + offset * bpm / 60.0 / sr;

        for (int fx = 0; fx < numFx; ++fx)
        {
            auto& s = st[(size_t) fx];
            const bool on = settings[(size_t) fx].on;
            const bool needsHistory = s.line.buf.getNumSamples() > 2;
            if (! on && s.mix <= 0.0f)
            {
                // Los efectos con memoria siguen grabando para responder al instante.
                if (needsHistory)
                    for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) s.line.push (c, block.getSample (c, i)); s.line.advance(); }
                continue;
            }
            float* wp[2] = { wet.getWritePointer (0), wet.getWritePointer (1) };
            juce::AudioBuffer<float> w (wp, 2, n);
            for (int c = 0; c < 2; ++c) w.copyFrom (c, 0, block, c, 0, n);
            render (fx, w, settings[(size_t) fx], blockPpq, bpm);

            const float target = on ? 1.0f : 0.0f, step = (float) (1.0 / (0.01 * sr));
            float m = s.mix;
            for (int i = 0; i < n; ++i)
            {
                m = target > m ? juce::jmin (target, m + step) : juce::jmax (target, m - step);
                for (int c = 0; c < 2; ++c)
                {
                    const float d = block.getSample (c, i);
                    block.setSample (c, i, d + (w.getSample (c, i) - d) * m);
                }
            }
            s.mix = m;
        }
    }
}

void Rack::render (int fx, juce::AudioBuffer<float>& b, const FxSettings& p, double ppq, double bpm)
{
    auto& s = st[(size_t) fx];
    const int n = b.getNumSamples();
    const double bps = bpm / 60.0 / sr, spb = 60.0 / bpm * sr;
    float* d[2] = { b.getWritePointer (0), b.getWritePointer (1) };
    const float twoPi = juce::MathConstants<float>::twoPi;

    switch ((Fx) fx)
    {
        case Fx::saturation:
        case Fx::distortion:
        {
            const float k = 1.0f - std::exp (-twoPi * (800.0f * std::pow (20.0f, p.p1)) / (float) sr);
            const float out = p.p3 * 2.0f;
            for (int i = 0; i < n; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    s.z[c][0] += k * (shape (fx, d[c][i], p) - s.z[c][0]);
                    d[c][i] = s.z[c][0] * out;
                }
            break;
        }
        case Fx::groove:
        case Fx::pump:
        case Fx::gate:
            for (int i = 0; i < n; ++i)
            {
                s.env[0] += 0.02f * (rhythmGain (fx, ppq + i * bps, p) - s.env[0]); // suaviza chasquidos
                d[0][i] *= s.env[0]; d[1][i] *= s.env[0];
            }
            break;
        case Fx::timeGate:
        case Fx::halfTime:
        case Fx::stutter:
            for (int i = 0; i < n; ++i)
            {
                double pos = 0, len = 1;
                const double off = timeOffset (fx, ppq + i * bps, p, pos, len);
                const float smooth = 0.002f + 0.03f * ((Fx) fx == Fx::timeGate || (Fx) fx == Fx::halfTime ? p.p2 : p.p2 * 0.5f);
                const double fade = smooth * spb;
                float g = (float) juce::jlimit (0.0, 1.0, juce::jmin (pos * spb / fade, (len - pos) * spb / fade));
                if ((Fx) fx == Fx::stutter)
                {
                    const double slice = juce::jmin (len, syncBeats (p.sync)), local = std::fmod (pos, slice);
                    g = (float) juce::jlimit (0.0, 1.0, juce::jmin (local * spb / fade, (slice - local) * spb / fade));
                    g *= 1.0f - p.p3 * (float) (pos / len);
                }
                for (int c = 0; c < 2; ++c)
                {
                    const float in = d[c][i];
                    s.line.push (c, in);
                    float v = s.line.read (c, (float) (off * spb)) * g;
                    if ((Fx) fx == Fx::halfTime) { s.z[c][0] += (0.05f + 0.95f * p.p3) * (v - s.z[c][0]); v = s.z[c][0]; }
                    d[c][i] = in + (v - in) * p.amount;
                }
                s.line.advance();
            }
            break;
        case Fx::filter:
        {
            auto& f = svf[0];
            using T = juce::dsp::StateVariableTPTFilterType;
            f.setType (p.p2 < 0.33f ? T::lowpass : p.p2 < 0.66f ? T::bandpass : T::highpass);
            f.setResonance (0.707f + p.p1 * 6.0f);
            for (int i = 0; i < n; ++i)
            {
                if ((i & 15) == 0)
                {
                    const float lfo = p.p3 * 0.5f * std::sin (twoPi * frac ((ppq + i * bps) / (syncBeats (p.sync))));
                    const float a = juce::jlimit (0.0f, 1.0f, p.amount + lfo);
                    const float hz = p.p2 < 0.33f ? 18000.0f * std::pow (0.008f, a) : 40.0f * std::pow (120.0f, a);
                    f.setCutoffFrequency (juce::jmin (hz, (float) sr * 0.45f));
                }
                for (int c = 0; c < 2; ++c) d[c][i] = f.processSample (c, d[c][i]);
            }
            break;
        }
        case Fx::eq:
        {
            const float g[3] = { (p.p1 - .5f) * 24.0f * p.amount, (p.p2 - .5f) * 24.0f * p.amount, (p.p3 - .5f) * 24.0f * p.amount };
            if (g[0] != eqCache[0] || g[1] != eqCache[1] || g[2] != eqCache[2])
            {
                using C = juce::dsp::IIR::ArrayCoefficients<float>;
                for (int c = 0; c < 2; ++c)
                {
                    *eqF[c][0].coefficients = C::makeLowShelf (sr, 150.0f, 0.7f, juce::Decibels::decibelsToGain (g[0]));
                    *eqF[c][1].coefficients = C::makePeakFilter (sr, 1200.0f, 0.8f, juce::Decibels::decibelsToGain (g[1]));
                    *eqF[c][2].coefficients = C::makeHighShelf (sr, 6000.0f, 0.7f, juce::Decibels::decibelsToGain (g[2]));
                }
                std::copy (g, g + 3, eqCache);
            }
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                    d[c][i] = eqF[c][2].processSample (eqF[c][1].processSample (eqF[c][0].processSample (d[c][i])));
            break;
        }
        case Fx::pitch:
        {
            const float semis = std::round ((p.p1 - .5f) * 24.0f) + (p.p3 - .5f);
            const float ratio = std::pow (2.0f, semis / 12.0f), win = (float) sr * (0.02f + 0.08f * p.p2);
            for (int i = 0; i < n; ++i)
            {
                s.phase = frac (s.phase + (1.0f - ratio) / win);
                for (int c = 0; c < 2; ++c)
                {
                    const float in = d[c][i];
                    s.line.push (c, in);
                    float out = 0;
                    for (int tap = 0; tap < 2; ++tap)
                    {
                        const float ph = frac (s.phase + tap * 0.5);
                        out += s.line.read (c, ph * win + 1.0f) * std::pow (std::sin (ph * juce::MathConstants<float>::pi), 2.0f);
                    }
                    d[c][i] = in + (out - in) * p.amount;
                }
                s.line.advance();
            }
            break;
        }
        case Fx::chorus:
        case Fx::flanger:
        {
            const bool fl = (Fx) fx == Fx::flanger;
            const float hz = fl ? (float) (bpm / 60.0 / (syncBeats (p.sync))) : 0.1f + 4.0f * p.p1;
            const float base = (float) sr * (fl ? 0.001f : 0.008f + 0.02f * p.p3);
            const float depth = (float) sr * (fl ? 0.004f : 0.006f) * p.p2;
            const float fb = fl ? p.p3 * 0.9f : 0.0f;
            for (int i = 0; i < n; ++i)
            {
                s.phase = fl ? (double) frac ((ppq + i * bps) / syncBeats (p.sync) + p.p1) : (double) frac (s.phase + hz / sr);
                for (int c = 0; c < 2; ++c)
                {
                    const float in = d[c][i];
                    const float lfo = 0.5f + 0.5f * std::sin (twoPi * (float) (s.phase + c * 0.25));
                    const float v = s.line.read (c, base + depth * lfo);
                    s.line.push (c, in + v * fb);
                    d[c][i] = in + v * p.amount;
                    d[c][i] *= 1.0f / (1.0f + 0.4f * p.amount);
                }
                s.line.advance();
            }
            break;
        }
        case Fx::phaser:
        {
            phaser.setRate ((float) juce::jlimit (0.01, 20.0, bpm / 60.0 / syncBeats (p.sync) * (0.5 + p.p1)));
            phaser.setDepth (p.p2);
            phaser.setFeedback (p.p3 * 0.9f);
            phaser.setCentreFrequency (900.0f);
            phaser.setMix (p.amount * 0.5f);
            juce::dsp::AudioBlock<float> blk (b);
            phaser.process (juce::dsp::ProcessContextReplacing<float> (blk));
            break;
        }
        case Fx::delay:
        {
            const float time = (float) (syncBeats (p.sync) * spb);
            const float fb = p.p1 * 0.9f, tone = 0.05f + 0.9f * p.p2;
            for (int i = 0; i < n; ++i)
            {
                const float l = s.line.read (0, time), r = s.line.read (1, time);
                s.z[0][0] += tone * (l - s.z[0][0]); s.z[1][0] += tone * (r - s.z[1][0]);
                const bool ping = p.p3 > 0.5f;
                s.line.push (0, ping ? 0.5f * (d[0][i] + d[1][i]) + s.z[1][0] * fb : d[0][i] + s.z[0][0] * fb);
                s.line.push (1, ping ? s.z[0][0] * fb : d[1][i] + s.z[1][0] * fb);
                d[0][i] += l * p.amount * 1.4f; d[1][i] += r * p.amount * 1.4f;
                s.line.advance();
            }
            break;
        }
        case Fx::reverb:
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = p.p1; rp.damping = p.p2; rp.width = p.p3;
            rp.wetLevel = p.amount * 0.6f; rp.dryLevel = 0.5f * (1.0f - p.amount * 0.3f);
            reverb.setParameters (rp);
            reverb.processStereo (d[0], d[1], n);
            break;
        }
        case Fx::width:
        {
            const float w = 1.0f + (p.p1 * 2.0f - 1.0f) * p.amount, haas = (float) sr * 0.018f * p.p2;
            const float out = p.p3 * 2.0f;
            for (int i = 0; i < n; ++i)
            {
                s.line.push (0, 0.5f * (d[0][i] + d[1][i]));
                const float late = s.line.read (0, haas + 1.0f);
                const float mid = 0.5f * (d[0][i] + d[1][i]);
                float side = 0.5f * (d[0][i] - d[1][i]) + (mid - late) * 0.5f * p.p2 * p.amount;
                side *= w;
                d[0][i] = (mid + side) * out; d[1][i] = (mid - side) * out;
                s.line.advance();
            }
            break;
        }
        case Fx::transient:
        {
            const float fast = 1.0f - std::exp (-1.0f / (0.001f * (float) sr)), slow = 1.0f - std::exp (-1.0f / (0.04f * (float) sr));
            const float att = (p.p1 - .5f) * 2.0f * p.amount, sus = (p.p2 - .5f) * 2.0f * p.amount, out = p.p3 * 2.0f;
            for (int i = 0; i < n; ++i)
            {
                const float a = juce::jmax (std::abs (d[0][i]), std::abs (d[1][i]));
                s.env[0] += (a > s.env[0] ? fast : fast * 0.05f) * (a - s.env[0]);
                s.env[1] += (a > s.env[1] ? slow : slow * 0.2f) * (a - s.env[1]);
                const float t = juce::jlimit (0.0f, 1.0f, (s.env[0] - s.env[1]) / (s.env[0] + 1e-5f));
                const float g = juce::jlimit (0.1f, 4.0f, 1.0f + att * t * 2.0f + sus * (1.0f - t)) * out;
                d[0][i] *= g; d[1][i] *= g;
            }
            break;
        }
        case Fx::compressor:
        {
            const float at = 1.0f - std::exp (-1.0f / ((0.001f + 0.08f * p.p1) * (float) sr));
            const float re = 1.0f - std::exp (-1.0f / ((0.02f + 0.5f * p.p2) * (float) sr));
            const float th = -40.0f * p.amount, make = juce::Decibels::decibelsToGain (p.p3 * 18.0f);
            for (int i = 0; i < n; ++i)
            {
                const float a = juce::jmax (std::abs (d[0][i]), std::abs (d[1][i]));
                s.env[0] += (a > s.env[0] ? at : re) * (a - s.env[0]);
                const float db = juce::Decibels::gainToDecibels (s.env[0]);
                const float g = db > th ? juce::Decibels::decibelsToGain ((th - db) * 0.75f) * make : make;
                d[0][i] *= g; d[1][i] *= g;
            }
            break;
        }
        case Fx::count: break;
    }
}
}
