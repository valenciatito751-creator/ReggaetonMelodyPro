#include "PluginEditor.h"

namespace rmp
{
namespace
{
    struct Meters : public juce::Component
    {
        Processor& proc; float l = 0, r = 0;
        explicit Meters (Processor& p) : proc (p) {}
        void tick()
        {
            l = juce::jmax (proc.peakL.exchange (0.0f), l * 0.82f);
            r = juce::jmax (proc.peakR.exchange (0.0f), r * 0.82f);
            repaint();
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, getLocalBounds(), "Nivel");
            auto area = getLocalBounds().reduced (12).withTrimmedTop (20);
            const int barWidth = area.getWidth() / 2;
            for (float level : { l, r })
            {
                auto bar = area.removeFromLeft (barWidth).reduced (6, 0);
                const float db = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level) + 48.0f) / 48.0f);
                const int segments = 16;
                for (int i = 0; i < segments; ++i)
                {
                    const bool lit = db * segments > (float) i;
                    const auto c = i > 13 ? juce::Colour (0xffff3d7f) : i > 9 ? col::purple : col::blue;
                    g.setColour (lit ? c : c.withAlpha (0.12f));
                    g.fillRoundedRectangle ((float) bar.getX(), (float) bar.getBottom() - (float) (i + 1) * bar.getHeight() / segments,
                                            (float) bar.getWidth(), (float) bar.getHeight() / segments - 2.0f, 2.0f);
                }
            }
        }
    };
    struct Scope : public juce::Component
    {
        Processor& proc;
        explicit Scope (Processor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, getLocalBounds(), "Forma de onda");
            const auto r = getLocalBounds().toFloat().reduced (10.0f).withTrimmedTop (16.0f);
            juce::Path p;
            const int start = proc.scopePos.load(), n = (int) r.getWidth();
            for (int i = 0; i < n; ++i)
            {
                const float v = proc.scope[(size_t) ((start + i * Processor::scopeSize / juce::jmax (1, n)) % Processor::scopeSize)];
                const float y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * r.getHeight() * 0.5f;
                if (i == 0) p.startNewSubPath (r.getX(), y); else p.lineTo (r.getX() + (float) i, y);
            }
            glow (g, p, col::cyan, 1.3f);
        }
    };
    // Arrastrar la melodía como archivo MIDI al Channel Rack / playlist de FL Studio.
    struct MidiDrag : public juce::Component
    {
        Processor& proc; bool dragging = false;
        explicit MidiDrag (Processor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (2.0f);
            juce::Path p; p.addRoundedRectangle (r, 6.0f);
            g.setColour (col::panel2); g.fillPath (p);
            glow (g, p, col::cyan, 1.0f);
            g.setColour (col::text);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            g.drawText ("ARRASTRAR MIDI", getLocalBounds(), juce::Justification::centred);
        }
        void mouseDrag (const juce::MouseEvent&) override
        {
            if (dragging) return;
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ReggaetonMelodyPro.mid");
            if (! proc.exportMidi (f)) return;
            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
        }
        void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    };
}

struct Editor::Body : public juce::Component
{
    Body (Processor& p, Editor& owner)
        : proc (p), files (p), meters (p), scope (p), drag (p),
          keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        auto go = [&owner] (int i) { owner.showTab (i); };
        pages.push_back (makeHomePage (p, files, go));
        pages.push_back (makeToolsPage (p, files));
        pages.push_back (makeUrbanPage (p));
        pages.push_back (makeFxPage (p));
        pages.push_back (makePresetsPage (p));
        pages.push_back (makeAnalyzerPage (p, files, go));
        pages.push_back (makeSettingsPage (p));
        const char* names[] = { "INICIO", "MIDI TOOLS", "MELODÍAS URBANAS", "EFECTOS PRO", "PRESETS", "ANALIZADOR AUDIO", "AJUSTES" };
        for (int i = 0; i < 7; ++i)
        {
            auto* t = tabs.add (new juce::TextButton (U (names[i])));
            t->onClick = [&owner, i] { owner.showTab (i); };
            addAndMakeVisible (t);
            addChildComponent (*pages[(size_t) i]);
        }
        play.setButtonText ("PLAY"); stop.setButtonText ("STOP");
        play.onClick = [this] { proc.play(); };
        stop.onClick = [this] { proc.stop(); };
        midi.setButtonText ("Exportar MIDI"); wav.setButtonText ("Exportar WAV"); open.setButtonText ("Abrir"); save.setButtonText ("Guardar");
        midi.onClick = [this] { files.exportMidi(); };
        wav.onClick = [this] { files.exportWav (false); };
        open.onClick = [this] { files.openProject(); };
        save.onClick = [this] { files.saveProject(); };
        bpm.setSliderStyle (juce::Slider::IncDecButtons);
        bpm.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 52, 28);
        bpmAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "bpm", bpm);
        keys.setLowestVisibleKey (48);
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, col::purple);
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::blue.withAlpha (0.4f));
        for (juce::Component* c : std::initializer_list<juce::Component*> { &play, &stop, &midi, &wav, &open, &save, &bpm, &meters, &scope, &drag, &keys })
            addAndMakeVisible (c);
        setSize (baseW, baseH);
        show (0);
    }
    void show (int index)
    {
        for (int i = 0; i < (int) pages.size(); ++i)
        {
            pages[(size_t) i]->setVisible (i == index);
            tabs[i]->setToggleState (i == index, juce::dontSendNotification);
        }
        pages[(size_t) index]->refresh();
    }
    void paint (juce::Graphics& g) override
    {
        g.setGradientFill ({ juce::Colour (0xff0d1030), 0, 0, col::bg, 0, (float) getHeight(), false });
        g.fillAll();
        // Logotipo VM MUSIC
        const juce::Rectangle<float> logo (14, 10, 58, 58);
        g.setGradientFill ({ col::blue, logo.getX(), logo.getY(), col::purple, logo.getRight(), logo.getBottom(), false });
        g.fillRoundedRectangle (logo, 12.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (25.0f, juce::Font::bold | juce::Font::italic)));
        g.drawText ("VM", logo.withTrimmedBottom (14), juce::Justification::centred);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText ("MUSIC", logo.withTrimmedTop (38), juce::Justification::centred);
        g.setColour (col::text);
        g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
        g.drawText ("REGGAETON MELODY PRO", 86, 12, 420, 34, juce::Justification::centredLeft);
        g.setColour (col::cyan);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText (U ("CREA – EDITA – TRANSFORMA – PRODUCE   ·   by Vaker Flow"), 88, 46, 420, 18, juce::Justification::centredLeft);
        juce::Path led; led.startNewSubPath (0, 78); led.lineTo ((float) getWidth(), 78);
        glow (g, led, col::violet, 1.5f);
        g.setColour (col::dim);
        g.drawText ("BPM", bpm.getX() - 36, bpm.getY(), 32, bpm.getHeight(), juce::Justification::centredRight);
    }
    void resized() override
    {
        play.setBounds (540, 22, 70, 36);
        stop.setBounds (612, 22, 70, 36);
        bpm.setBounds (728, 25, 110, 30);
        open.setBounds (858, 22, 72, 36);
        save.setBounds (932, 22, 82, 36);
        midi.setBounds (1016, 22, 126, 36);
        wav.setBounds (1144, 22, 124, 36);
        auto r = getLocalBounds().withTrimmedTop (82).reduced (10, 0);
        auto tabRow = r.removeFromTop (36);
        const int w = tabRow.getWidth() / 7;
        for (auto* t : tabs) t->setBounds (tabRow.removeFromLeft (w));
        r.removeFromTop (8);
        auto bottom = r.removeFromBottom (118);
        r.removeFromBottom (8);
        for (auto& p : pages) p->setBounds (r);
        bottom.removeFromBottom (8);
        meters.setBounds (bottom.removeFromRight (110));
        bottom.removeFromRight (8);
        auto s = bottom.removeFromRight (280);
        drag.setBounds (s.removeFromBottom (30));
        scope.setBounds (s.withTrimmedBottom (4));
        bottom.removeFromRight (8);
        keys.setBounds (bottom);
        keys.setKeyWidth ((float) bottom.getWidth() / 29.0f);
    }
    Processor& proc;
    FileActions files;
    std::vector<std::unique_ptr<Page>> pages;
    juce::OwnedArray<juce::TextButton> tabs;
    juce::TextButton play, stop, midi, wav, open, save;
    juce::Slider bpm;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttach;
    Meters meters;
    Scope scope;
    MidiDrag drag;
    juce::MidiKeyboardComponent keys;
};

Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    body = std::make_unique<Body> (p, *this);
    addAndMakeVisible (*body);
    setResizable (true, true);
    setResizeLimits (baseW * 3 / 4, baseH * 3 / 4, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW, baseH);
    proc.addChangeListener (this);
    startTimerHz (30);
}
Editor::~Editor()
{
    proc.removeChangeListener (this);
    body.reset();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}
void Editor::showTab (int i) { body->show (i); }
void Editor::changeListenerCallback (juce::ChangeBroadcaster*) { for (auto& p : body->pages) p->refresh(); }
void Editor::timerCallback()
{
    body->meters.tick();
    body->scope.repaint();
    body->play.setToggleState (proc.isPlaying(), juce::dontSendNotification);
}
void Editor::paint (juce::Graphics& g) { g.fillAll (col::bg); }
void Editor::resized()
{
    if (body != nullptr)
        body->setTransform (juce::AffineTransform::scale ((float) getWidth() / baseW, (float) getHeight() / baseH));
}
}
