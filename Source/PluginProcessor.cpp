#include "PluginProcessor.h"
#include "UI/PluginEditor.h"

namespace rmp
{
static juce::String fxId (int i, const char* suffix) { return "fx" + juce::String (i) + "_" + suffix; }

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using F = juce::AudioParameterFloat;
    auto unit = [&l] (const juce::String& id, const juce::String& name, float def)
    { l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0, 1), def)); };

    l.add (std::make_unique<F> (juce::ParameterID { "bpm", 1 }, "BPM", juce::NormalisableRange<float> (60, 200, 0.5f), 95));
    l.add (std::make_unique<F> (juce::ParameterID { "master", 1 }, "Volumen", juce::NormalisableRange<float> (-36, 12, 0.1f), 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "instrument", 1 }, "Instrumento", instrumentNames(), 0));
    unit ("attack", "Ataque", 0.0f);
    unit ("release", "Release", 0.3f);
    unit ("cutoff", "Brillo", 0.8f);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hostSync", 1 }, "Seguir DAW", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "midiOut", 1 }, "Salida MIDI", false));

    for (int i = 0; i < numFx; ++i)
    {
        const auto& info = fxInfo (i);
        const auto& d = info.presets[0];
        const auto name = U (info.name);
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { fxId (i, "on"), 1 }, name + " ON", false));
        unit (fxId (i, "amt"), name + " intensidad", d.amount);
        unit (fxId (i, "p1"), name + " " + U (info.p1), d.p1);
        unit (fxId (i, "p2"), name + " " + U (info.p2), d.p2);
        unit (fxId (i, "p3"), name + " " + U (info.p3), d.p3);
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { fxId (i, "sync"), 1 }, name + " sync", syncNames(), d.sync));
    }
    return l;
}

Processor::Processor()
    : AudioProcessor (BusesProperties()
                    #if ! JucePlugin_IsSynth
                      .withInput ("Entrada", juce::AudioChannelSet::stereo(), true)
                    #endif
                      .withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "params", layout())
{
    gen.bars = 4;
    clip.set (generateMelody (gen, seed), false);
    library.push_back ({ "Idea 1", clip.get() });
    active.reserve (256);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
   #if ! JucePlugin_IsSynth
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
   #else
    return true;
   #endif
}

void Processor::prepareToPlay (double sampleRate, int block)
{
    sr = sampleRate;
    synth.prepare (sr);
    rack.prepare (sr, block);
    keyboard.reset();
    active.clear();
}

void Processor::setValue (const juce::String& id, float v)
{
    if (auto* p = params.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

std::array<FxSettings, numFx> Processor::fxSettings() const
{
    static const auto ids = []
    {
        std::array<std::array<juce::String, 6>, numFx> a;
        const char* s[] = { "on", "amt", "p1", "p2", "p3", "sync" };
        for (int i = 0; i < numFx; ++i) for (int k = 0; k < 6; ++k) a[(size_t) i][(size_t) k] = fxId (i, s[k]);
        return a;
    }();
    std::array<FxSettings, numFx> out;
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = { value (ids[i][0]) > 0.5f, value (ids[i][1]), value (ids[i][2]), value (ids[i][3]), value (ids[i][4]), (int) value (ids[i][5]) };
    return out;
}

void Processor::play (bool useSourceAudio)
{
    sourceMode = useSourceAudio;
    restart = true;
    playing = true;
}
void Processor::stop() { playing = false; stopRequest = true; position = 0.0; }

// Genera los eventos MIDI del clip dentro del bloque.
void Processor::sequence (juce::MidiBuffer& midi, int num, double bpm)
{
    const juce::SpinLock::ScopedTryLockType l (clip.lock);
    if (! l.isLocked()) return;
    const auto& c = clip.get();
    if (c.lengthBeats <= 0) return;
    clipLength = c.lengthBeats;
    const double bps = bpm / 60.0 / sr, span = num * bps;
    const double start = std::fmod (freeBeats, c.lengthBeats);

    for (auto it = active.begin(); it != active.end();)
    {
        if (it->remaining < span)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, it->pitch), juce::jlimit (0, num - 1, (int) (it->remaining / bps)));
            it = active.erase (it);
        }
        else { it->remaining -= span; ++it; }
    }
    for (auto& n : c.notes)
    {
        double rel = n.start - start;
        if (rel < 0) rel += c.lengthBeats; // vuelta del bucle
        if (rel < span && active.size() < 250)
        {
            const int offset = juce::jlimit (0, num - 1, (int) (rel / bps));
            midi.addEvent (juce::MidiMessage::noteOn (1, n.pitch, n.velocity), offset);
            const double remaining = rel + n.length * 0.995 - span;
            if (remaining > 0) active.push_back ({ n.pitch, remaining });
            else midi.addEvent (juce::MidiMessage::noteOff (1, n.pitch), num - 1);
        }
    }
    position = start;
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int num = buffer.getNumSamples();
   #if JucePlugin_IsSynth
    buffer.clear();
   #endif

    double bpm = value ("bpm");
    bool hostRunning = false;
    double ppq = freeBeats;
    if (value ("hostSync") > 0.5f && wrapperType != wrapperType_Standalone)
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (pos->getIsPlaying())
                    if (auto q = pos->getPpqPosition()) { hostRunning = true; ppq = juce::jmax (0.0, *q); }
            }
    bpmNow = bpm;

    const bool playingNow = playing.load();
    const bool src = sourceMode.load();
    // En la versión efecto el clip solo suena con el botón propio.
    const bool clipRunning = ! src && (playingNow || (JucePlugin_IsSynth && hostRunning));
    if (restart.exchange (false)) { freeBeats = 0; sourcePos = 0; }
    if (hostRunning) freeBeats = ppq; else ppq = freeBeats;

    juce::MidiBuffer events;
    events.addEvents (midi, 0, num, 0);
    keyboard.processNextMidiBuffer (events, 0, num, true);

    if (stopRequest.exchange (false) || (wasRunning && ! clipRunning))
    {
        for (auto& a : active) events.addEvent (juce::MidiMessage::noteOff (1, a.pitch), 0);
        active.clear();
    }
    if (clipRunning) sequence (events, num, bpm);
    wasRunning = clipRunning;

    synth.instrument = (int) value ("instrument");
    synth.attack = value ("attack");
    synth.release = value ("release");
    synth.cutoff = value ("cutoff");

    if (buffer.getNumChannels() >= 2)
    {
        int done = 0;
        for (const auto m : events)
        {
            const int at = juce::jlimit (0, num, m.samplePosition);
            if (at > done) { synth.render (buffer, done, at - done); done = at; }
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) synth.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) synth.noteOff (msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) synth.allOff();
        }
        if (num > done) synth.render (buffer, done, num - done);

        if (src && playingNow)
        {
            const juce::SpinLock::ScopedTryLockType l (sourceLock);
            if (l.isLocked() && source.getNumSamples() > 1)
            {
                const double step = sourceSr / sr;
                for (int i = 0; i < num; ++i)
                {
                    if (sourcePos >= source.getNumSamples() - 1) sourcePos = 0;
                    const int p = (int) sourcePos; const float f = (float) (sourcePos - p);
                    for (int c = 0; c < 2; ++c)
                    {
                        const float* s = source.getReadPointer (juce::jmin (c, source.getNumChannels() - 1));
                        buffer.addSample (c, i, s[p] * (1 - f) + s[p + 1] * f);
                    }
                    sourcePos += step;
                }
            }
        }

        rack.process (buffer, fxSettings(), ppq, bpm);
        buffer.applyGain (juce::Decibels::decibelsToGain (value ("master")));
        peakL = juce::jmax (peakL.load(), buffer.getMagnitude (0, 0, num));
        peakR = juce::jmax (peakR.load(), buffer.getMagnitude (1, 0, num));
        int w = scopePos.load();
        for (int i = 0; i < num; ++i) { scope[(size_t) w] = buffer.getSample (0, i); w = (w + 1) % scopeSize; }
        scopePos = w;
    }

    freeBeats += num * bpm / 60.0 / sr;
    if (playingNow && ! src && ! hostRunning && clipLength > 0) position = std::fmod (freeBeats, clipLength);

    midi.clear();
    if (value ("midiOut") > 0.5f) midi.addEvents (events, 0, num, 0);
}

void Processor::generate (bool newIdea)
{
    if (newIdea) { seed = juce::Random::getSystemRandom().nextInt (1000000) + 1; variation = 0; }
    else ++variation;
    clip.set (generateMelody (gen, seed, variation));
    library.push_back ({ melodyTypes()[gen.type] + " " + noteNames()[gen.key] + " #" + juce::String ((int) library.size() + 1), clip.get() });
    if (library.size() > 100) library.erase (library.begin());
    sendChangeMessage();
}

void Processor::transform (int index)
{
    clip.set (applyTransform (clip.get(), index, context(), juce::Random::getSystemRandom().nextInt (1000000)));
    library.push_back ({ transformNames()[index] + " #" + juce::String ((int) library.size() + 1), clip.get() });
    if (library.size() > 100) library.erase (library.begin());
    sendChangeMessage();
}

void Processor::applyPreset (const Preset& p)
{
    gen.style = p.category; gen.type = p.type; gen.scale = (Scale) p.scale; gen.timeSig = p.timeSig;
    gen.key = p.key; gen.complexity = p.complexity; gen.octave = p.octave;
    setValue ("bpm", p.bpm); setValue ("instrument", (float) p.instrument);
    setValue ("attack", p.attack); setValue ("release", p.release); setValue ("cutoff", p.cutoff);
    for (int i = 0; i < numFx; ++i) setValue (fxId (i, "on"), 0);
    for (auto& f : p.fx)
    {
        const int i = (int) f.fx;
        const auto& pre = fxInfo (i).presets[(size_t) f.preset];
        setValue (fxId (i, "on"), 1); setValue (fxId (i, "amt"), f.amount);
        setValue (fxId (i, "p1"), pre.p1); setValue (fxId (i, "p2"), pre.p2); setValue (fxId (i, "p3"), pre.p3);
        setValue (fxId (i, "sync"), (float) pre.sync);
    }
    generate (true);
}

juce::ValueTree Processor::toTree (bool withClip)
{
    juce::ValueTree root ("RMP");
    root.appendChild (params.copyState(), nullptr);
    juce::ValueTree g ("gen");
    g.setProperty ("type", gen.type, nullptr).setProperty ("style", gen.style, nullptr).setProperty ("key", gen.key, nullptr)
     .setProperty ("scale", (int) gen.scale, nullptr).setProperty ("timeSig", gen.timeSig, nullptr).setProperty ("bars", gen.bars, nullptr)
     .setProperty ("octave", gen.octave, nullptr).setProperty ("complexity", gen.complexity, nullptr)
     .setProperty ("velocity", gen.velocity, nullptr).setProperty ("seed", seed, nullptr).setProperty ("variation", variation, nullptr);
    root.appendChild (g, nullptr);
    if (withClip)
    {
        juce::ValueTree c ("clip");
        c.setProperty ("length", clip.get().lengthBeats, nullptr);
        for (auto& n : clip.get().notes)
        {
            juce::ValueTree t ("n");
            t.setProperty ("p", n.pitch, nullptr).setProperty ("s", n.start, nullptr).setProperty ("l", n.length, nullptr).setProperty ("v", n.velocity, nullptr);
            c.appendChild (t, nullptr);
        }
        root.appendChild (c, nullptr);
    }
    return root;
}

bool Processor::fromTree (const juce::ValueTree& root)
{
    if (! root.hasType ("RMP")) return false;
    const auto p = root.getChildWithName ("params");
    if (p.isValid()) params.replaceState (p.createCopy());
    const auto g = root.getChildWithName ("gen");
    if (g.isValid())
    {
        auto get = [&g] (const char* id, int def, int lo, int hi) { return juce::jlimit (lo, hi, (int) g.getProperty (id, def)); };
        gen.type = get ("type", 3, 0, 15); gen.style = get ("style", 0, 0, 11); gen.key = get ("key", 9, 0, 11);
        gen.scale = (Scale) get ("scale", 1, 0, 6); gen.timeSig = get ("timeSig", 0, 0, 2); gen.bars = get ("bars", 4, 1, 64);
        gen.octave = get ("octave", 5, 2, 7); gen.complexity = get ("complexity", 3, 1, 5); gen.velocity = get ("velocity", 100, 1, 127);
        seed = (juce::int64) g.getProperty ("seed", 2026); variation = (int) g.getProperty ("variation", 0);
    }
    const auto c = root.getChildWithName ("clip");
    if (c.isValid())
    {
        Clip out;
        out.lengthBeats = juce::jlimit (1.0, 1024.0, (double) c.getProperty ("length", 16.0));
        for (const auto& t : c)
            out.notes.push_back ({ (int) t.getProperty ("p"), (double) t.getProperty ("s"), (double) t.getProperty ("l"), (float) t.getProperty ("v") });
        out.tidy();
        clip.set (out);
    }
    sendChangeMessage();
    return true;
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = toTree (true).createXml()) copyXmlToBinary (*xml, dest);
}
void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size)) fromTree (juce::ValueTree::fromXml (*xml));
}
bool Processor::saveProject (const juce::File& f)
{
    auto xml = toTree (true).createXml();
    return xml != nullptr && xml->writeTo (f);
}
bool Processor::saveUserPreset (const juce::File& f)
{
    auto xml = toTree (false).createXml();
    return xml != nullptr && f.getParentDirectory().createDirectory() && xml->writeTo (f);
}
bool Processor::loadProject (const juce::File& f)
{
    auto xml = juce::parseXML (f);
    return xml != nullptr && fromTree (juce::ValueTree::fromXml (*xml));
}

void Processor::setSourceAudio (juce::AudioBuffer<float>&& b, double sampleRate)
{
    const juce::SpinLock::ScopedLockType l (sourceLock);
    source = std::move (b);
    sourceSr = sampleRate;
    sourcePos = 0;
}

// Render sin conexión: clip (o audio cargado) + instrumento + rack + volumen.
bool Processor::exportWav (const juce::File& file, bool useSource)
{
    const double rate = 44100.0, bpm = value ("bpm"), spb = 60.0 / bpm * rate;
    const Clip c = clip.get();
    if (useSource && source.getNumSamples() < 2) return false;
    const int body = useSource ? (int) (source.getNumSamples() * rate / sourceSr) : (int) (c.lengthBeats * spb);
    const int total = body + (int) (rate * 2.0); // cola de reverb/delay
    juce::AudioBuffer<float> out (2, total);
    out.clear();

    if (useSource)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* s = source.getReadPointer (juce::jmin (ch, source.getNumChannels() - 1));
            for (int i = 0; i < body; ++i)
            {
                const double x = i * sourceSr / rate; const int p = juce::jmin ((int) x, source.getNumSamples() - 2);
                out.setSample (ch, i, s[p] + (s[p + 1] - s[p]) * (float) (x - p));
            }
        }
    }
    else
    {
        Synth s; s.prepare (rate);
        s.instrument = (int) value ("instrument"); s.attack = value ("attack"); s.release = value ("release"); s.cutoff = value ("cutoff");
        struct Ev { int at; bool on; int pitch; float vel; };
        std::vector<Ev> ev;
        for (auto& n : c.notes)
        {
            ev.push_back ({ (int) (n.start * spb), true, n.pitch, n.velocity });
            ev.push_back ({ (int) ((n.start + n.length * 0.995) * spb), false, n.pitch, 0 });
        }
        std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at || (a.at == b.at && ! a.on && b.on); });
        int done = 0;
        for (auto& e : ev)
        {
            const int at = juce::jlimit (0, total, e.at);
            if (at > done) { s.render (out, done, at - done); done = at; }
            if (e.on) s.noteOn (e.pitch, e.vel); else s.noteOff (e.pitch);
        }
        s.render (out, done, total - done);
    }

    auto offline = std::make_unique<Rack>();
    offline->prepare (rate, 512);
    offline->process (out, fxSettings(), 0.0, bpm);
    out.applyGain (juce::Decibels::decibelsToGain (value ("master")));
    const float peak = out.getMagnitude (0, total);
    if (peak > 0.99f) out.applyGain (0.99f / peak);

    file.deleteFile();
    std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());
    if (stream == nullptr) return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), rate, 2, 24, {}, 0));
    if (writer == nullptr) return false;
    stream.release();
    return writer->writeFromAudioSampleBuffer (out, 0, total);
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new rmp::Processor(); }
