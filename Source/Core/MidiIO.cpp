#include "MidiIO.h"

namespace rmp
{
juce::MidiFile toMidiFile (const Clip& c, double bpm, int timeSig)
{
    const int ppq = 960;
    juce::MidiMessageSequence meta, track;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (60000000.0 / bpm)));
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (timeSig == 2 ? 6 : timeSig == 1 ? 3 : 4, timeSig == 2 ? 8 : 4));
    for (auto& n : c.notes)
    {
        track.addEvent (juce::MidiMessage::noteOn (1, n.pitch, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (n.velocity * 127.0f))), std::round (n.start * ppq));
        track.addEvent (juce::MidiMessage::noteOff (1, n.pitch), std::round ((n.start + n.length) * ppq));
    }
    track.sort();
    track.updateMatchedPairs();
    juce::MidiFile f;
    f.setTicksPerQuarterNote (ppq);
    f.addTrack (meta);
    f.addTrack (track);
    return f;
}
bool saveMidi (const Clip& c, const juce::File& file, double bpm, int timeSig)
{
    file.deleteFile();
    juce::FileOutputStream out (file);
    return out.openedOk() && toMidiFile (c, bpm, timeSig).writeTo (out);
}
bool loadMidi (const juce::File& file, Clip& out, double beatsPerBar)
{
    juce::FileInputStream in (file);
    juce::MidiFile f;
    if (! in.openedOk() || ! f.readFrom (in) || f.getTimeFormat() <= 0) return false;
    const double ppq = f.getTimeFormat();
    Clip c;
    double end = beatsPerBar;
    for (int t = 0; t < f.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*f.getTrack (t));
        seq.updateMatchedPairs();
        for (auto* e : seq)
            if (e->message.isNoteOn() && e->noteOffObject != nullptr)
            {
                const double s = e->message.getTimeStamp() / ppq;
                const double len = e->noteOffObject->message.getTimeStamp() / ppq - s;
                c.notes.push_back ({ e->message.getNoteNumber(), s, len, e->message.getFloatVelocity() });
                end = juce::jmax (end, s + len);
            }
    }
    if (c.notes.empty()) return false;
    c.lengthBeats = juce::jmin (256.0, std::ceil (end / beatsPerBar - 0.001) * beatsPerBar);
    c.tidy();
    out = c;
    return true;
}
}
