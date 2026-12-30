#include "../Source/PluginProcessor.h"
#include "../Source/Core/Analyzer.h"
#include <cstdio>

using namespace rmp;
static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
    if (! ok) ++failures;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    Processor p;
    p.setPlayConfigDetails (0, 2, 44100, 256);
    p.prepareToPlay (44100, 256);
    p.setValue ("midiOut", 1);

    auto run = [&p] (int blocks, int& noteOns, int& noteOffs)
    {
        float peak = 0; bool finite = true; noteOns = noteOffs = 0;
        juce::AudioBuffer<float> b (2, 256);
        for (int i = 0; i < blocks; ++i)
        {
            juce::MidiBuffer midi;
            p.processBlock (b, midi);
            for (const auto m : midi) { noteOns += m.getMessage().isNoteOn(); noteOffs += m.getMessage().isNoteOff(); }
            peak = juce::jmax (peak, b.getMagnitude (0, 256));
            for (int s = 0; s < 256; ++s) finite = finite && std::isfinite (b.getSample (0, s));
        }
        return finite ? peak : -1.0f;
    };

    int on = 0, off = 0;
    check (run (20, on, off) == 0.0f && on == 0, "detenido: silencio");
    p.play();
    const int loopBlocks = (int) (16 * 60.0 / 95.0 * 44100 / 256);
    const float peak = run (loopBlocks * 2, on, off);
    check (peak > 0.01f, "PLAY: el clip suena");
    check (std::abs (on - 2 * (int) p.clip.get().notes.size()) <= 1, "PLAY: dos vueltas envian todas las notas por MIDI (" + juce::String (on) + ")");
    p.stop();
    run (1000, on, off);
    check (run (10, on, off) < 0.001f, "STOP: no quedan notas colgadas");

    bool sound = true;
    for (auto& preset : factoryPresets())
    {
        p.applyPreset (preset);
        p.play();
        const float v = run (600, on, off);
        sound = sound && v > 0.005f && v < 8.0f;
        if (! (v > 0.005f && v < 8.0f)) std::printf ("  preset %s pico %f\n", preset.name, v);
        p.stop();
    }
    check (sound, juce::String ((int) factoryPresets().size()) + " presets de fabrica suenan");

    auto project = juce::File::createTempFile (".rmproj");
    p.applyPreset (factoryPresets()[0]);
    const auto notes = p.clip.get().notes.size();
    check (p.saveProject (project), "proyecto: guardar");
    p.applyPreset (factoryPresets()[8]);
    check (p.loadProject (project) && p.clip.get().notes.size() == notes && p.value ("bpm") == factoryPresets()[0].bpm
           && p.gen.key == factoryPresets()[0].key, "proyecto: cargar recupera notas, BPM y tonalidad");
    project.deleteFile();

    auto wavFile = juce::File::createTempFile (".wav");
    check (p.exportWav (wavFile, false), "exportar WAV");
    juce::AudioFormatManager formats; formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (wavFile));
    check (reader != nullptr && reader->lengthInSamples > 44100 * 9, "WAV legible y con la duracion esperada");
    if (reader != nullptr)
    {
        juce::AudioBuffer<float> a (2, (int) reader->lengthInSamples);
        reader->read (&a, 0, a.getNumSamples(), 0, true, true);
        check (a.getMagnitude (0, a.getNumSamples()) > 0.02f, "WAV contiene audio");
        const auto rate = reader->sampleRate;
        p.setSourceAudio (std::move (a), rate);
        p.play (true);
        check (run (400, on, off) > 0.01f && on == 0, "audio cargado suena a traves del rack");
    }
    wavFile.deleteFile();
    std::printf ("\n%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
