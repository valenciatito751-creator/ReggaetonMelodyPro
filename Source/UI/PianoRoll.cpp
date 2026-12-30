#include "PianoRoll.h"

namespace rmp
{
PianoRoll::PianoRoll (Processor& p, ClipModel& m, bool showPlayhead) : proc (p), model (m), playhead (showPlayhead)
{
    model.addChangeListener (this);
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}
PianoRoll::~PianoRoll() { model.removeChangeListener (this); }

void PianoRoll::timerCallback()
{
    if (! playhead || ! isShowing()) return;
    const double h = proc.isPlaying() && ! proc.isPlayingSource() ? proc.playheadBeats() : -1.0;
    if (h != lastHead) { lastHead = h; repaint(); }
}

void PianoRoll::frameNotes()
{
    int lo = 127, hi = 0;
    for (auto& n : model.get().notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
    const int rows = juce::jmax (12, (int) (gridH() / rowH));
    topPitch = juce::jlimit (rows, 127, hi >= lo ? (hi + lo) / 2 + rows / 2 : 84);
    scrollX = 0; zoom = 1.0;
    repaint();
}

int PianoRoll::noteAt (juce::Point<float> p) const
{
    const auto& notes = model.get().notes;
    for (int i = (int) notes.size() - 1; i >= 0; --i)
    {
        const auto& n = notes[(size_t) i];
        if (juce::Rectangle<float> (xFor (n.start), yFor (n.pitch), (float) juce::jmax (4.0, n.length * beatW()), (float) rowH).contains (p))
            return i;
    }
    return -1;
}

void PianoRoll::paint (juce::Graphics& g)
{
    const auto& c = model.get();
    g.fillAll (col::bg);
    const int gh = gridH();
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (keysW, 0, getWidth() - keysW, gh);
        for (int p = topPitch; yFor (p) < gh && p >= 0; --p)
        {
            const bool black = juce::MidiMessage::isMidiNoteBlack (p);
            g.setColour (black ? col::panel.darker (0.3f) : col::panel);
            g.fillRect ((float) keysW, yFor (p), (float) getWidth(), (float) rowH - 1.0f);
        }
        for (double b = 0; b <= c.lengthBeats + 0.001; b += 0.25)
        {
            const bool beat = std::fmod (b, 1.0) < 0.001;
            const bool bar = std::fmod (b, proc.gen.beatsPerBar()) < 0.001;
            if (! beat && beatW() < 28) continue;
            g.setColour (bar ? col::violet.withAlpha (0.8f) : col::line.withAlpha (beat ? 0.9f : 0.35f));
            g.fillRect (xFor (b), 0.0f, bar ? 1.5f : 1.0f, (float) gh);
        }
        for (auto& n : c.notes)
        {
            const juce::Rectangle<float> r (xFor (n.start), yFor (n.pitch) + 0.5f,
                                            (float) juce::jmax (4.0, n.length * beatW() - 1.0), (float) rowH - 1.5f);
            const auto colour = n.selected ? col::cyan : col::blue.interpolatedWith (col::purple, n.velocity);
            g.setColour (colour.withAlpha (0.25f));
            g.fillRoundedRectangle (r.expanded (2.0f), 4.0f);
            g.setColour (colour);
            g.fillRoundedRectangle (r, 3.0f);
            if (r.getWidth() > 26 && rowH >= 11)
            {
                g.setColour (col::bg);
                g.setFont (10.0f);
                g.drawText (noteName (n.pitch), r.reduced (3, 0), juce::Justification::centredLeft, false);
            }
        }
        if (drag == Drag::box)
        {
            g.setColour (col::cyan.withAlpha (0.2f));
            g.fillRect (juce::Rectangle<float> (anchor, current));
        }
        if (playhead && lastHead >= 0)
        {
            g.setColour (col::cyan);
            g.fillRect (xFor (lastHead), 0.0f, 2.0f, (float) gh);
        }
    }
    // Teclas
    for (int p = topPitch; yFor (p) < gh && p >= 0; --p)
    {
        const bool black = juce::MidiMessage::isMidiNoteBlack (p);
        g.setColour (black ? juce::Colour (0xff15182c) : juce::Colour (0xffd9ddf2));
        g.fillRect (0.0f, yFor (p), (float) keysW - 2.0f, (float) rowH - 1.0f);
        if (p % 12 == 0)
        {
            g.setColour (col::violet);
            g.setFont (10.0f);
            g.drawText (noteName (p), 2, (int) yFor (p), keysW - 6, (int) rowH, juce::Justification::centredRight);
        }
    }
    // Carril de velocidad
    g.setColour (col::panel2);
    g.fillRect (0, gh, getWidth(), velH);
    g.setColour (col::dim);
    g.setFont (11.0f);
    g.drawText ("VEL", 4, gh + 4, keysW - 6, 14, juce::Justification::centred);
    g.reduceClipRegion (keysW, gh, getWidth() - keysW, velH);
    for (auto& n : c.notes)
    {
        const float x = xFor (n.start), h = n.velocity * (velH - 6);
        g.setColour (n.selected ? col::cyan : col::violet);
        g.fillRect (x, (float) getHeight() - h, 3.0f, h);
        g.fillEllipse (x - 2.0f, (float) getHeight() - h - 3.0f, 7.0f, 7.0f);
    }
}

void PianoRoll::mouseMove (const juce::MouseEvent& e)
{
    const int i = noteAt (e.position);
    auto shapeCursor = juce::MouseCursor::NormalCursor;
    if (i >= 0)
    {
        const auto& n = model.get().notes[(size_t) i];
        shapeCursor = e.position.x > xFor (n.start + n.length) - 6 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor;
    }
    setMouseCursor (shapeCursor);
}

void PianoRoll::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    anchor = current = e.position;
    drag = Drag::none;
    Clip c = model.get();

    if (e.position.x < keysW)
    {
        const int p = pitchAt (e.position.y);
        if (p >= 0 && p < 128) proc.keyboard.noteOn (1, p, 0.8f);
        dragIndex = p;
        return;
    }
    if (e.position.y >= gridH())
    {
        model.pushUndo();
        drag = Drag::velocity;
        before = c;
        mouseDrag (e);
        return;
    }
    int i = noteAt (e.position);
    if (e.mods.isPopupMenu()) // clic derecho borra
    {
        if (i >= 0) { model.pushUndo(); c.notes.erase (c.notes.begin() + i); commit (c); }
        return;
    }
    if (i < 0 && (e.mods.isCommandDown() || e.mods.isShiftDown())) { drag = Drag::box; return; }

    model.pushUndo();
    if (i < 0) // dibujar
    {
        const double start = snapped (beatAt (e.position.x));
        if (start < 0 || start >= c.lengthBeats) return;
        for (auto& n : c.notes) n.selected = false;
        c.notes.push_back ({ pitchAt (e.position.y), start, juce::jmin (juce::jmax (snap, 0.25), c.lengthBeats - start), 0.8f, true });
        i = (int) c.notes.size() - 1;
        drag = Drag::resize;
    }
    else
    {
        if (e.mods.isShiftDown()) c.notes[(size_t) i].selected = ! c.notes[(size_t) i].selected;
        else if (! c.notes[(size_t) i].selected)
        {
            for (auto& n : c.notes) n.selected = false;
            c.notes[(size_t) i].selected = true;
        }
        const auto& n = c.notes[(size_t) i];
        drag = e.position.x > xFor (n.start + n.length) - 6 ? Drag::resize : Drag::move;
    }
    dragIndex = i;
    before = c;
    proc.keyboard.noteOn (1, juce::jlimit (0, 127, c.notes[(size_t) i].pitch), 0.7f);
    commit (c);
}

void PianoRoll::mouseDrag (const juce::MouseEvent& e)
{
    current = e.position;
    if (drag == Drag::none) return;
    if (drag == Drag::box) { repaint(); return; }
    Clip c = before;
    if (drag == Drag::velocity)
    {
        const float v = juce::jlimit (0.05f, 1.0f, ((float) getHeight() - e.position.y) / (velH - 6));
        c = model.get();
        for (auto& n : c.notes)
            if (std::abs (xFor (n.start) - e.position.x) < 6) n.velocity = v;
        commit (c);
        return;
    }
    const double dBeats = std::round ((e.position.x - anchor.x) / beatW() / snap) * snap;
    const int dPitch = juce::roundToInt ((anchor.y - e.position.y) / rowH);
    for (auto& n : c.notes)
    {
        if (! n.selected) continue;
        if (drag == Drag::move)
        {
            n.start = juce::jlimit (0.0, c.lengthBeats - 0.05, n.start + dBeats);
            n.pitch = juce::jlimit (0, 127, n.pitch + dPitch);
        }
        else n.length = juce::jlimit (juce::jmin (snap, n.length), c.lengthBeats - n.start, n.length + dBeats);
    }
    commit (c);
}

void PianoRoll::mouseUp (const juce::MouseEvent& e)
{
    proc.keyboard.allNotesOff (1);
    Clip c = model.get();
    if (drag == Drag::box)
    {
        const juce::Rectangle<float> box (anchor, e.position);
        for (auto& n : c.notes)
            n.selected = box.intersects (juce::Rectangle<float> (xFor (n.start), yFor (n.pitch), (float) (n.length * beatW()), (float) rowH));
        commit (c);
    }
    else if (drag == Drag::move || drag == Drag::resize) { c.tidy(); commit (c); }
    drag = Drag::none;
    repaint();
}

void PianoRoll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const double maxScroll = (getWidth() - keysW) * (zoom - 1.0);
    if (e.mods.isCommandDown()) zoom = juce::jlimit (1.0, 16.0, zoom * (w.deltaY > 0 ? 1.2 : 1 / 1.2));
    else if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY))
        scrollX -= (w.deltaX + w.deltaY) * 300.0;
    else topPitch = juce::jlimit ((int) (gridH() / rowH), 127, topPitch + (w.deltaY > 0 ? 3 : -3));
    scrollX = juce::jlimit (0.0, juce::jmax (0.0, maxScroll), scrollX);
    repaint();
}

void PianoRoll::copy()
{
    clipboard.clear();
    for (auto& n : model.get().notes) if (n.selected) clipboard.push_back (n);
    if (clipboard.empty()) clipboard = model.get().notes;
}
void PianoRoll::paste()
{
    if (clipboard.empty()) return;
    Clip c = model.get();
    double first = 1.0e9, after = 0;
    for (auto& n : clipboard) first = juce::jmin (first, n.start);
    for (auto& n : c.notes) { after = juce::jmax (after, n.start + n.length); n.selected = false; }
    // Pega después de la última nota; amplía el patrón si hace falta.
    const double at = std::ceil (after - 0.05);
    for (auto n : clipboard)
    {
        n.start = at + n.start - first; n.selected = true;
        while (n.start >= c.lengthBeats && c.lengthBeats < 512) c.lengthBeats += proc.gen.beatsPerBar();
        c.notes.push_back (n);
    }
    c.tidy();
    model.set (c);
}
void PianoRoll::deleteSelected()
{
    Clip c = model.get();
    c.notes.erase (std::remove_if (c.notes.begin(), c.notes.end(), [] (const Note& n) { return n.selected; }), c.notes.end());
    model.set (c);
}
void PianoRoll::selectAll()
{
    Clip c = model.get();
    for (auto& n : c.notes) n.selected = true;
    commit (c);
}

bool PianoRoll::keyPressed (const juce::KeyPress& k)
{
    const bool cmd = k.getModifiers().isCommandDown();
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { deleteSelected(); return true; }
    if (cmd && code == 'C') { copy(); return true; }
    if (cmd && code == 'V') { paste(); return true; }
    if (cmd && code == 'A') { selectAll(); return true; }
    if (cmd && code == 'Z') { model.undoStep(); return true; }
    if (cmd && code == 'Y') { model.redoStep(); return true; }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        Clip c = model.get();
        transpose (c, (code == juce::KeyPress::upKey ? 1 : -1) * (k.getModifiers().isShiftDown() ? 12 : 1));
        model.set (c);
        return true;
    }
    return false;
}
}
