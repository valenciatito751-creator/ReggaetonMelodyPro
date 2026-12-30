#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace rmp
{
class PianoRoll : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    PianoRoll (Processor&, ClipModel&, bool showPlayhead);
    ~PianoRoll() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    double snap = 0.25;
    void copy();
    void paste();
    void deleteSelected();
    void selectAll();
    void frameNotes();   // centra la vista en las notas

private:
    static constexpr int keysW = 46, velH = 56;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
    void timerCallback() override;
    double beatW() const { return (getWidth() - keysW) * zoom / juce::jmax (1.0, model.get().lengthBeats); }
    int gridH() const { return getHeight() - velH; }
    float xFor (double beat) const { return (float) (keysW + beat * beatW() - scrollX); }
    float yFor (int pitch) const { return (float) ((topPitch - pitch) * rowH); }
    double beatAt (float x) const { return (x - keysW + scrollX) / beatW(); }
    int pitchAt (float y) const { return topPitch - (int) std::floor (y / rowH); }
    int noteAt (juce::Point<float>) const;
    double snapped (double b) const { return std::floor (b / snap + 1.0e-6) * snap; }
    void commit (const Clip& c) { model.set (c, false); }

    Processor& proc;
    ClipModel& model;
    bool playhead;
    static inline std::vector<Note> clipboard;
    int topPitch = 88;
    double zoom = 1.0, scrollX = 0.0, rowH = 12.0, lastHead = -1;
    enum class Drag { none, move, resize, velocity, box } drag = Drag::none;
    Clip before;
    int dragIndex = -1;
    juce::Point<float> anchor, current;
};
}
