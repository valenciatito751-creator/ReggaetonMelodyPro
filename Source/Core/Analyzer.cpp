#include "Analyzer.h"

namespace rmp
{
namespace
{
    constexpr double rate = 22050.0;
    constexpr int hop = 256, fftOrder = 12, fftSize = 1 << fftOrder;

    std::vector<float> toMono (const juce::AudioBuffer<float>& b, double sr)
    {
        std::vector<float> mono ((size_t) b.getNumSamples(), 0.0f);
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                mono[(size_t) i] += b.getSample (c, i) / (float) b.getNumChannels();
        const double ratio = sr / rate;
        const int n = juce::jmax (0, (int) ((double) mono.size() / ratio) - 2);
        std::vector<float> out ((size_t) n, 0.0f);
        // Promedio previo sencillo como antialias al reducir la frecuencia de muestreo.
        const int avg = juce::jmax (1, juce::roundToInt (ratio));
        for (int i = 0; i < n; ++i)
        {
            const int p = (int) (i * ratio);
            float s = 0.0f; int k = 0;
            for (; k < avg && p + k < (int) mono.size(); ++k) s += mono[(size_t) (p + k)];
            out[(size_t) i] = s / (float) juce::jmax (1, k);
        }
        return out;
    }

    double detectBpm (const std::vector<float>& onset, double fps)
    {
        if (onset.size() < (size_t) (fps * 2)) return 0.0;
        float mean = 0; for (float v : onset) mean += v;
        mean /= (float) onset.size();
        auto ac = [&] (double lag)
        {
            double s = 0; int n = 0;
            for (size_t i = (size_t) std::ceil (lag); i < onset.size(); ++i, ++n)
            {
                const double j = (double) i - lag;
                const size_t a = (size_t) j; const double f = j - (double) a;
                const double prev = onset[a] * (1.0 - f) + onset[juce::jmin (a + 1, onset.size() - 1)] * f;
                s += (onset[i] - mean) * (prev - mean);
            }
            return n > 0 ? s / n : 0.0;
        };
        double best = 0, bestBpm = 0;
        for (double bpm = 65.0; bpm <= 190.0; bpm += 0.25)
        {
            const double lag = fps * 60.0 / bpm;
            const double w = std::exp (-0.5 * std::pow (std::log2 (bpm / 100.0) / 0.8, 2.0)); // preferencia urbana
            const double score = (ac (lag) + 0.5 * ac (lag * 2) + 0.25 * ac (lag * 4)) * w;
            if (score > best) { best = score; bestBpm = bpm; }
        }
        return std::round (bestBpm * 2.0) / 2.0;
    }

    struct Frame { std::vector<std::pair<int, float>> pitches; float rms = 0.0f; };

    // YIN: altura fundamental de una ventana.
    int yinPitch (const float* x, int w, float& clarity)
    {
        const int minTau = (int) (rate / 1500.0), maxTau = (int) (rate / 40.0);
        std::vector<float> d ((size_t) maxTau + 1, 1.0f);
        float running = 0.0f;
        for (int tau = 1; tau <= maxTau; ++tau)
        {
            float s = 0.0f;
            for (int i = 0; i < w; ++i) { const float diff = x[i] - x[i + tau]; s += diff * diff; }
            running += s;
            d[(size_t) tau] = running > 0 ? s * (float) tau / running : 1.0f;
        }
        for (int tau = minTau; tau < maxTau; ++tau)
            if (d[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < maxTau && d[(size_t) tau + 1] < d[(size_t) tau]) ++tau;
                const float a = d[(size_t) tau - 1], b = d[(size_t) tau], c = d[(size_t) tau + 1];
                const float den = a + c - 2 * b;
                const double t = tau + (std::abs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f);
                clarity = 1.0f - b;
                return juce::roundToInt (69.0 + 12.0 * std::log2 (rate / t / 440.0));
            }
        clarity = 0.0f;
        return -1;
    }

    // Suma armónica iterativa sobre el espectro (polifonía aproximada).
    void polyPitches (std::vector<float> mag, Frame& f)
    {
        const double binHz = rate / fftSize;
        float total = 0; for (float m : mag) total = juce::jmax (total, m);
        if (total <= 0) return;
        float first = 0;
        for (int voice = 0; voice < 4; ++voice)
        {
            float bestScore = 0; int bestPitch = -1;
            for (int p = 36; p <= 96; ++p)
            {
                const double f0 = 440.0 * std::pow (2.0, (p - 69) / 12.0);
                auto peak = [&] (double hz)
                {
                    const int lo = (int) std::floor (hz * 0.985 / binHz), hi = (int) std::ceil (hz * 1.015 / binHz);
                    float m = 0;
                    for (int b = juce::jmax (1, lo); b <= hi && b < (int) mag.size(); ++b) m = juce::jmax (m, mag[(size_t) b]);
                    return m;
                };
                const float fund = peak (f0);
                if (fund < total * 0.08f) continue; // exige fundamental presente
                float s = fund;
                for (int h = 2; h <= 6; ++h) s += peak (f0 * h) * (float) std::pow (0.7, h - 1);
                if (s > bestScore) { bestScore = s; bestPitch = p; }
            }
            if (bestPitch < 0 || (voice > 0 && bestScore < first * 0.3f)) break;
            if (voice == 0) first = bestScore;
            f.pitches.push_back ({ bestPitch, bestScore });
            const double f0 = 440.0 * std::pow (2.0, (bestPitch - 69) / 12.0);
            for (int h = 1; h <= 12; ++h) // resta los armónicos encontrados
                for (int b = (int) std::floor (f0 * h * 0.97 / binHz) - 1; b <= (int) std::ceil (f0 * h * 1.03 / binHz) + 1; ++b)
                    if (b >= 0 && b < (int) mag.size()) mag[(size_t) b] *= 0.05f;
        }
    }
}

AnalysisResult analyzeAudio (const juce::AudioBuffer<float>& input, double sampleRate, bool polyphonic,
                             const std::function<bool()>& shouldCancel)
{
    AnalysisResult res;
    if (sampleRate <= 0 || input.getNumSamples() == 0) return res;
    auto x = toMono (input, sampleRate);
    if (x.size() < (size_t) fftSize) return res;
    const int frames = (int) (x.size() / hop);
    x.resize (x.size() + fftSize * 2, 0.0f);

    juce::dsp::FFT fft (fftOrder);
    juce::dsp::WindowingFunction<float> window (fftSize, juce::dsp::WindowingFunction<float>::hann, false);
    std::vector<float> data (fftSize * 2), prev (fftSize / 2, 0.0f), onset ((size_t) frames, 0.0f);
    std::vector<std::array<float, 12>> chroma ((size_t) frames);
    std::vector<Frame> fr ((size_t) frames);
    float maxRms = 0;

    for (int i = 0; i < frames; ++i)
    {
        if (shouldCancel && shouldCancel()) return res;
        const float* p = x.data() + i * hop;
        float e = 0; for (int k = 0; k < 1024; ++k) e += p[k] * p[k];
        fr[(size_t) i].rms = std::sqrt (e / 1024.0f);
        maxRms = juce::jmax (maxRms, fr[(size_t) i].rms);

        std::fill (data.begin(), data.end(), 0.0f);
        std::copy (p, p + fftSize, data.begin());
        window.multiplyWithWindowingTable (data.data(), fftSize);
        fft.performFrequencyOnlyForwardTransform (data.data());

        chroma[(size_t) i].fill (0.0f);
        float flux = 0;
        for (int b = 1; b < fftSize / 2; ++b)
        {
            const float m = data[(size_t) b];
            flux += juce::jmax (0.0f, std::log1p (m) - std::log1p (prev[(size_t) b]));
            prev[(size_t) b] = m;
            const double hz = b * rate / fftSize;
            if (hz > 55 && hz < 2000)
                chroma[(size_t) i][(size_t) (juce::roundToInt (69 + 12 * std::log2 (hz / 440.0)) % 12)] += m * m;
        }
        onset[(size_t) i] = flux;
        if (polyphonic) polyPitches (std::vector<float> (data.begin(), data.begin() + fftSize / 2), fr[(size_t) i]);
    }

    const double fps = rate / hop;
    res.bpm = detectBpm (onset, fps);
    const double bpm = res.bpm > 0 ? res.bpm : 95.0;

    for (int i = 0; i < frames; ++i)
    {
        auto& f = fr[(size_t) i];
        const bool silent = f.rms < juce::jmax (0.004f, maxRms * 0.06f);
        if (silent) { f.pitches.clear(); continue; }
        if (! polyphonic)
        {
            float clarity = 0;
            const int p = yinPitch (x.data() + i * hop, 1024, clarity);
            if (p >= 24 && p <= 108) f.pitches.push_back ({ p, clarity });
        }
    }

    // Agrupa fotogramas consecutivos en notas, tolerando huecos breves.
    Clip clip;
    const double beatsPerFrame = bpm / 60.0 / fps;
    const int minFrames = polyphonic ? 8 : 5;
    for (int p = 24; p <= 108; ++p)
    {
        int start = -1, last = -1; float vel = 0;
        auto close = [&]
        {
            if (start >= 0 && last - start + 1 >= minFrames)
                clip.notes.push_back ({ p, start * beatsPerFrame, (last - start + 1) * beatsPerFrame,
                                        juce::jlimit (0.3f, 1.0f, std::sqrt (vel / juce::jmax (1e-6f, maxRms))) });
            start = -1; vel = 0;
        };
        for (int i = 0; i < frames; ++i)
        {
            bool on = false;
            for (auto& v : fr[(size_t) i].pitches) if (v.first == p) on = true;
            if (! on) continue;
            // Un aumento brusco de energía indica una nota repetida.
            const bool attack = start >= 0 && i > 4 && i - start > 8 && fr[(size_t) i].rms > fr[(size_t) i - 4].rms * 1.8f
                                && onset[(size_t) i] > 0.0f;
            if (start >= 0 && (i - last > 4 || attack)) close();
            if (start < 0) start = i;
            last = i;
            vel = juce::jmax (vel, fr[(size_t) i].rms);
        }
        close();
    }
    const double seconds = input.getNumSamples() / sampleRate;
    clip.lengthBeats = juce::jlimit (4.0, 1024.0, std::ceil (seconds * bpm / 60.0 / 4.0 - 0.05) * 4.0);
    clip.tidy();
    res.clip = clip;

    // Tonalidad: perfiles de Krumhansl-Kessler.
    std::array<double, 12> total {};
    for (int i = 0; i < frames; ++i) for (int k = 0; k < 12; ++k) total[(size_t) k] += std::sqrt (chroma[(size_t) i][(size_t) k]);
    const double maj[] = { 6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88 };
    const double min[] = { 6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17 };
    double best = -2;
    for (int mode = 0; mode < 2; ++mode)
        for (int k = 0; k < 12; ++k)
        {
            const double* prof = mode == 0 ? maj : min;
            double mx = 0, my = 0;
            for (int i = 0; i < 12; ++i) { mx += total[(size_t) i] / 12; my += prof[i] / 12; }
            double num = 0, dx = 0, dy = 0;
            for (int i = 0; i < 12; ++i)
            {
                const double a = total[(size_t) ((i + k) % 12)] - mx, b = prof[i] - my;
                num += a * b; dx += a * a; dy += b * b;
            }
            const double c = num / std::sqrt (dx * dy + 1e-12);
            if (c > best) { best = c; res.key = k; res.scale = mode == 0 ? Scale::major : Scale::minor; }
        }
    res.keyConfidence = (float) juce::jlimit (0.0, 1.0, best);

    // Acordes por compás.
    const double barFrames = 4.0 * 60.0 / bpm * fps;
    for (int bar = 0; bar * barFrames < frames - barFrames * 0.25 && bar < 256; ++bar)
    {
        std::array<double, 12> c {};
        for (int i = (int) (bar * barFrames); i < juce::jmin (frames, (int) ((bar + 1) * barFrames)); ++i)
            for (int k = 0; k < 12; ++k) c[(size_t) k] += std::sqrt (chroma[(size_t) i][(size_t) k]);
        double sum = 0; for (double v : c) sum += v;
        if (sum < 1e-3) { res.chords.add ("-"); continue; }
        const int shapes[3][2] = { { 4, 7 }, { 3, 7 }, { 3, 6 } };
        const char* suffix[] = { "", "m", "dim" };
        double bs = -1; juce::String name;
        for (int q = 0; q < 3; ++q)
            for (int k = 0; k < 12; ++k)
            {
                const double s = c[(size_t) k] * 1.15 + c[(size_t) ((k + shapes[q][0]) % 12)]
                                 + c[(size_t) ((k + shapes[q][1]) % 12)] - (q == 2 ? sum * 0.03 : 0.0);
                if (s > bs) { bs = s; name = noteNames()[k] + suffix[q]; }
            }
        res.chords.add (name);
    }
    return res;
}
}
