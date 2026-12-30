#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Core/MelodyGenerator.h"
#include "Core/Transforms.h"
#include "Core/MidiIO.h"
#include "DSP/Effects.h"
#include "DSP/Synth.h"
#include "Presets.h"

namespace rmp
{
// Clip editable con deshacer/rehacer; el hilo de audio lo lee con tryLock.
class ClipModel : public juce::ChangeBroadcaster
{
public:
    const Clip& get() const { return clip; }
    void pushUndo() { undo.push_back (clip); if (undo.size() > 100) undo.erase (undo.begin()); redo.clear(); }
    void set (const Clip& c, bool undoable = true)
    {
        if (undoable) pushUndo();
        { const juce::SpinLock::ScopedLockType l (lock); clip = c; }
        sendChangeMessage();
    }
    void undoStep() { step (undo, redo); }
    void redoStep() { step (redo, undo); }
    juce::SpinLock lock;
private:
    void step (std::vector<Clip>& from, std::vector<Clip>& to)
    {
        if (from.empty()) return;
        to.push_back (clip);
        { const juce::SpinLock::ScopedLockType l (lock); clip = from.back(); }
        from.pop_back();
        sendChangeMessage();
    }
    Clip clip;
    std::vector<Clip> undo, redo;
};

struct Take { juce::String name; Clip clip; };

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster
{
public:
    Processor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Reggaeton Melody Pro"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState params;
    ClipModel clip;
    juce::MidiKeyboardState keyboard;

    GenSettings gen;
    juce::int64 seed = 2026;
    int variation = 0;
    std::vector<Take> library;              // historial de melodías generadas

    float value (const juce::String& id) const { return params.getRawParameterValue (id)->load(); }
    void setValue (const juce::String& id, float v);
    double currentBpm() const { return bpmNow.load(); }
    Context context() const { return { gen.key, gen.scale, gen.beatsPerBar() }; }

    void generate (bool newIdea);
    void transform (int index);
    void applyPreset (const Preset&);
    bool saveProject (const juce::File&);
    bool loadProject (const juce::File&);
    bool saveUserPreset (const juce::File&);
    bool exportWav (const juce::File&, bool sourceAudio);
    bool exportMidi (const juce::File& f) { return saveMidi (clip.get(), f, value ("bpm"), gen.timeSig); }

    // Transporte
    void play (bool useSourceAudio = false);
    void stop();
    bool isPlaying() const { return playing.load(); }
    bool isPlayingSource() const { return playing.load() && sourceMode.load(); }
    double playheadBeats() const { return position.load(); }

    // Audio cargado en el analizador (pasa por el rack de efectos).
    void setSourceAudio (juce::AudioBuffer<float>&&, double sampleRate);
    const juce::AudioBuffer<float>& sourceAudio() const { return source; }
    double sourceRate() const { return sourceSr; }

    // Medidores y osciloscopio
    std::atomic<float> peakL { 0 }, peakR { 0 };
    static constexpr int scopeSize = 2048;
    std::array<float, scopeSize> scope {};
    std::atomic<int> scopePos { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::array<FxSettings, numFx> fxSettings() const;
    juce::ValueTree toTree (bool withClip);
    bool fromTree (const juce::ValueTree&);
    void sequence (juce::MidiBuffer&, int numSamples, double bpm);

    Synth synth;
    Rack rack;
    double sr = 44100.0;
    std::atomic<bool> playing { false }, sourceMode { false }, stopRequest { false }, restart { false };
    std::atomic<double> position { 0.0 }, bpmNow { 95.0 };
    double freeBeats = 0.0, sourcePos = 0.0;
    bool wasRunning = false;
    double clipLength = 0.0;   // solo hilo de audio
    struct Active { int pitch; double remaining; };
    std::vector<Active> active;
    juce::AudioBuffer<float> source;
    double sourceSr = 44100.0;
    juce::SpinLock sourceLock;
};
}
