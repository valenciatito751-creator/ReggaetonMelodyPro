#include "Pages.h"
#include "../Core/Analyzer.h"

namespace rmp
{
namespace
{
    using Attach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void alert (const juce::String& message)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Reggaeton Melody Pro", message);
    }

    // Botonera: crea botones con acción y los coloca en rejilla.
    struct Buttons
    {
        juce::OwnedArray<juce::TextButton> list;
        juce::TextButton* add (juce::Component& parent, const juce::String& text, std::function<void()> fn)
        {
            auto* b = list.add (new juce::TextButton (text));
            b->onClick = std::move (fn);
            parent.addAndMakeVisible (b);
            return b;
        }
        void grid (juce::Rectangle<int> r, int columns, int rowHeight = 34)
        {
            const int w = r.getWidth() / juce::jmax (1, columns);
            for (int i = 0; i < list.size(); ++i)
                list[i]->setBounds (r.getX() + (i % columns) * w, r.getY() + (i / columns) * rowHeight, w, rowHeight);
        }
    };

    struct Knob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<Attach> attach;
        Knob()
        {
            label.setJustificationType (juce::Justification::centred);
            label.setFont (juce::Font (juce::FontOptions (12.0f)));
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
            addAndMakeVisible (slider);
            addAndMakeVisible (label);
        }
        void bind (Processor& p, const juce::String& id, const juce::String& name, bool percent = true)
        {
            attach.reset();
            label.setText (name, juce::dontSendNotification);
            attach = std::make_unique<Attach> (p.params, id, slider);
            if (percent) slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100)) + " %"; };
            else         slider.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
            slider.updateText();
        }
        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (16));
            slider.setBounds (r);
        }
    };

    struct Choice : public juce::Component
    {
        juce::ComboBox box;
        juce::Label label;
        std::function<void (int)> onPick;
        Choice()
        {
            label.setFont (juce::Font (juce::FontOptions (12.0f)));
            label.setColour (juce::Label::textColourId, col::dim);
            addAndMakeVisible (box);
            addAndMakeVisible (label);
            box.onChange = [this] { if (onPick) onPick (box.getSelectedItemIndex()); };
        }
        void set (const juce::String& name, const juce::StringArray& items, int index)
        {
            label.setText (name, juce::dontSendNotification);
            box.clear (juce::dontSendNotification);
            box.addItemList (items, 1);
            box.setSelectedItemIndex (index, juce::dontSendNotification);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (15));
            box.setBounds (r.removeFromTop (26));
        }
    };

    //==========================================================================
    struct HomePage : public Page
    {
        HomePage (Processor& p, FileActions& files, std::function<void (int)> go) : Page (p), roll (p, p.clip, true)
        {
            buttons.add (*this, U ("Generar melodía"), [this] { proc.generate (true); roll.frameNotes(); });
            buttons.add (*this, U ("Variación"), [this] { proc.generate (false); roll.frameNotes(); });
            buttons.add (*this, "Abrir proyecto", [&files] { files.openProject(); });
            buttons.add (*this, "Guardar proyecto", [&files] { files.saveProject(); });
            buttons.add (*this, "Audio a MIDI", [go] { go (5); });
            buttons.add (*this, "Rack de efectos", [go] { go (3); });
            addAndMakeVisible (roll);
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, top, "Inicio");
            g.setColour (col::text);
            g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
            g.drawText (U ("CREA – EDITA – TRANSFORMA – PRODUCE"), top.reduced (16).removeFromTop (46).withTrimmedTop (16), juce::Justification::centredLeft);
            g.setColour (col::dim);
            g.setFont (14.0f);
            g.drawText (U ("1. Elige un preset o genera una melodía   2. Edítala en MIDI TOOLS   3. Dale efectos   4. Arrastra el MIDI o exporta a FL Studio"),
                        top.reduced (16).withTrimmedTop (52).removeFromTop (20), juce::Justification::centredLeft);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            top = r.removeFromTop (150);
            buttons.grid (top.reduced (14).removeFromBottom (36), 6);
            r.removeFromTop (8);
            roll.setBounds (r);
            roll.frameNotes();
        }
        void refresh() override { roll.frameNotes(); }
        PianoRoll roll;
        Buttons buttons;
        juce::Rectangle<int> top;
    };

    //==========================================================================
    struct ToolsPage : public Page
    {
        ToolsPage (Processor& p, FileActions& files) : Page (p), roll (p, p.clip, true)
        {
            auto edit = [this] (std::function<void (Clip&)> fn) { Clip c = proc.clip.get(); fn (c); proc.clip.set (c); };
            buttons.add (*this, "Deshacer", [this] { proc.clip.undoStep(); });
            buttons.add (*this, "Rehacer", [this] { proc.clip.redoStep(); });
            buttons.add (*this, "Copiar", [this] { roll.copy(); });
            buttons.add (*this, "Pegar", [this] { roll.paste(); });
            buttons.add (*this, "Borrar sel.", [this] { roll.deleteSelected(); });
            buttons.add (*this, "Sel. todo", [this] { roll.selectAll(); });
            buttons.add (*this, "Cuantizar", [this, edit] { edit ([this] (Clip& c) { quantize (c, roll.snap); }); });
            buttons.add (*this, "Humanizar", [edit] { edit ([] (Clip& c) { juce::Random r; humanize (c, r); }); });
            buttons.add (*this, "Invertir", [this, edit] { edit ([this] (Clip& c) { invert (c, proc.context()); }); });
            buttons.add (*this, "Duplicar", [edit] { edit ([] (Clip& c) { duplicatePattern (c); }); });
            buttons.add (*this, "Semitono -", [edit] { edit ([] (Clip& c) { transpose (c, -1); }); });
            buttons.add (*this, "Semitono +", [edit] { edit ([] (Clip& c) { transpose (c, 1); }); });
            buttons.add (*this, "Octava -", [edit] { edit ([] (Clip& c) { transpose (c, -12); }); });
            buttons.add (*this, "Octava +", [edit] { edit ([] (Clip& c) { transpose (c, 12); }); });
            buttons.add (*this, "Armonizar", [this, edit] { edit ([this] (Clip& c) { harmonize (c, proc.context()); }); });
            buttons.add (*this, "Acordes", [this, edit] { edit ([this] (Clip& c) { makeChords (c, proc.context()); }); });
            buttons.add (*this, U ("Variación"), [this] { proc.transform (0); });
            buttons.add (*this, "Vaciar", [edit] { edit ([] (Clip& c) { c.notes.clear(); }); });
            buttons.add (*this, "Importar MIDI", [&files] { files.importMidi(); });
            buttons.add (*this, "Exportar MIDI", [&files] { files.exportMidi(); });
            snapBox.set ("Rejilla", { "1/4 (negra)", "1/8", "1/16", "1/32", "Tresillo" }, 2);
            snapBox.onPick = [this] (int i) { const double v[] = { 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0 }; roll.snap = v[juce::jlimit (0, 4, i)]; };
            addAndMakeVisible (snapBox);
            addAndMakeVisible (roll);
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, getLocalBounds().removeFromTop (96));
            g.setColour (col::dim);
            g.setFont (12.0f);
            g.drawText (U ("Clic: dibujar · arrastrar: mover · borde: duración · clic derecho: borrar · Ctrl+arrastrar: seleccionar · Ctrl+rueda: zoom · carril inferior: velocidad"),
                        getLocalBounds().removeFromBottom (16), juce::Justification::centred);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            auto bar = r.removeFromTop (96).reduced (8, 12);
            snapBox.setBounds (bar.removeFromRight (120).reduced (4, 8));
            buttons.grid (bar, 10, 36);
            r.removeFromBottom (18);
            r.removeFromTop (6);
            roll.setBounds (r);
            roll.frameNotes();
        }
        void refresh() override { roll.frameNotes(); }
        PianoRoll roll;
        Buttons buttons;
        Choice snapBox;
    };

    //==========================================================================
    struct UrbanPage : public Page, private juce::ListBoxModel
    {
        UrbanPage (Processor& p) : Page (p), roll (p, p.clip, true)
        {
            for (auto* c : { &type, &style, &key, &scale, &sig, &bars, &instrument, &octave, &complexity }) addAndMakeVisible (c);
            type.onPick = [this] (int i) { proc.gen.type = i; };
            style.onPick = [this] (int i) { proc.gen.style = i; };
            key.onPick = [this] (int i) { proc.gen.key = i; };
            scale.onPick = [this] (int i) { proc.gen.scale = (Scale) i; };
            sig.onPick = [this] (int i) { proc.gen.timeSig = i; };
            bars.onPick = [this] (int i) { proc.gen.bars = i == 0 ? 1 : 1 << i; };
            instrument.onPick = [this] (int i) { proc.setValue ("instrument", (float) i); };
            octave.onPick = [this] (int i) { proc.gen.octave = i + 2; };
            complexity.onPick = [this] (int i) { proc.gen.complexity = i + 1; };
            velocity.setSliderStyle (juce::Slider::LinearHorizontal);
            velocity.setRange (1, 127, 1);
            velocity.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 20);
            velocity.onValueChange = [this] { proc.gen.velocity = (int) velocity.getValue(); };
            addAndMakeVisible (velocity);
            bpm.setSliderStyle (juce::Slider::LinearHorizontal);
            bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 20);
            bpmAttach = std::make_unique<Attach> (p.params, "bpm", bpm);
            addAndMakeVisible (bpm);

            actions.add (*this, "GENERAR MELODÍA NUEVA", [this] { proc.generate (true); })->setButtonText (U ("GENERAR MELODÍA NUEVA"));
            actions.add (*this, U ("GENERAR VARIACIÓN"), [this] { proc.generate (false); });
            const auto names = transformNames();
            for (int i = 0; i < names.size(); ++i)
                transforms.add (*this, names[i], [this, i] { proc.transform (i); });

            list.setModel (this);
            list.setRowHeight (22);
            addAndMakeVisible (list);
            addAndMakeVisible (roll);
            refresh();
        }
        void refresh() override
        {
            const auto& g = proc.gen;
            type.set ("Tipo de melodía", melodyTypes(), g.type);
            style.set ("Estilo musical", styleNames(), g.style);
            key.set ("Tonalidad", noteNames(), g.key);
            scale.set ("Escala", scaleNames(), (int) g.scale);
            sig.set (U ("Compás"), timeSigNames(), g.timeSig);
            bars.set (U ("Nº de compases"), { "1", "2", "4", "8", "16" }, g.bars >= 16 ? 4 : g.bars >= 8 ? 3 : g.bars >= 4 ? 2 : g.bars >= 2 ? 1 : 0);
            instrument.set ("Instrumento", instrumentNames(), (int) proc.value ("instrument"));
            octave.set ("Octava", { "2", "3", "4", "5", "6", "7" }, g.octave - 2);
            complexity.set ("Complejidad", { "1 - Muy simple", "2 - Simple", "3 - Media", "4 - Rica", "5 - Compleja" }, g.complexity - 1);
            velocity.setValue (g.velocity, juce::dontSendNotification);
            list.updateContent();
            list.scrollToEnsureRowIsOnscreen ((int) proc.library.size() - 1);
            list.repaint();
            roll.frameNotes();
        }
        int getNumRows() override { return (int) proc.library.size(); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
        {
            if (row >= getNumRows()) return;
            if (selected) g.fillAll (col::violet.withAlpha (0.5f));
            g.setColour (col::text);
            g.setFont (12.0f);
            g.drawText (proc.library[(size_t) row].name, 8, 0, w - 8, h, juce::Justification::centredLeft);
        }
        void listBoxItemClicked (int row, const juce::MouseEvent&) override
        {
            if (row >= 0 && row < getNumRows()) { proc.clip.set (proc.library[(size_t) row].clip); roll.frameNotes(); }
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, left, "Generador inteligente");
            drawPanel (g, right, "Biblioteca de ideas");
            drawPanel (g, mid, "Transformaciones");
            g.setColour (col::dim);
            g.setFont (12.0f);
            g.drawText ("Velocidad MIDI", velocity.getBounds().translated (0, -15).withHeight (15), juce::Justification::centredLeft);
            g.drawText ("BPM", bpm.getBounds().translated (0, -15).withHeight (15), juce::Justification::centredLeft);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            left = r.removeFromLeft (330);
            auto a = left.reduced (12).withTrimmedTop (20);
            auto pair = [&a] (juce::Component& x, juce::Component& y)
            {
                auto row = a.removeFromTop (46);
                x.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (3, 0));
                y.setBounds (row.reduced (3, 0));
            };
            pair (type, style); pair (key, scale); pair (sig, bars); pair (instrument, octave);
            {
                auto row = a.removeFromTop (46);
                complexity.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (3, 0));
                velocity.setBounds (row.reduced (3, 0).withTrimmedTop (15).withHeight (26));
            }
            a.removeFromTop (15);
            bpm.setBounds (a.removeFromTop (24));
            a.removeFromTop (10);
            actions.grid (a.removeFromTop (80), 1, 40);
            r.removeFromLeft (8);
            right = r.removeFromRight (200);
            list.setBounds (right.reduced (6).withTrimmedTop (22));
            r.removeFromRight (8);
            mid = r.removeFromTop (138);
            transforms.grid (mid.reduced (8).withTrimmedTop (20), 4, 34);
            r.removeFromTop (8);
            roll.setBounds (r);
            roll.frameNotes();
        }
        Choice type, style, key, scale, sig, bars, instrument, octave, complexity;
        juce::Slider velocity, bpm;
        std::unique_ptr<Attach> bpmAttach;
        Buttons actions, transforms;
        juce::ListBox list;
        PianoRoll roll;
        juce::Rectangle<int> left, right, mid;
    };

    //==========================================================================
    struct FxCurveView : public juce::Component
    {
        Processor& proc; int fx = 0;
        explicit FxCurveView (Processor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            const juce::String id = "fx" + juce::String (fx) + "_";
            const FxSettings s { true, proc.value (id + "amt"), proc.value (id + "p1"), proc.value (id + "p2"), proc.value (id + "p3"), (int) proc.value (id + "sync") };
            const auto r = getLocalBounds().toFloat().reduced (4.0f);
            g.setColour (col::bg);
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (col::line.withAlpha (0.6f));
            for (int i = 1; i < 4; ++i)
            {
                g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / 4), r.getY(), r.getBottom());
                g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4), r.getX(), r.getRight());
            }
            juce::Path path;
            const int n = juce::jmax (2, (int) r.getWidth());
            for (int i = 0; i < n; ++i)
            {
                const float x = (float) i / (float) (n - 1);
                const float y = r.getBottom() - 6.0f - juce::jlimit (0.0f, 1.0f, fxCurve (fx, x, s)) * (r.getHeight() - 12.0f);
                if (i == 0) path.startNewSubPath (r.getX(), y); else path.lineTo (r.getX() + x * r.getWidth(), y);
            }
            glow (g, path, proc.value (id + "on") > 0.5f ? col::cyan : col::dim);
        }
    };

    struct FxCard : public juce::Component
    {
        Processor& proc; int fx;
        juce::ToggleButton on { "ON" };
        juce::Slider amount { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<ButtonAttach> onAttach;
        std::unique_ptr<Attach> amountAttach;
        std::function<void (int)> onSelect;
        bool selected = false;
        FxCard (Processor& p, int i) : proc (p), fx (i)
        {
            const juce::String id = "fx" + juce::String (i) + "_";
            addAndMakeVisible (on);
            addAndMakeVisible (amount);
            onAttach = std::make_unique<ButtonAttach> (p.params, id + "on", on);
            amountAttach = std::make_unique<Attach> (p.params, id + "amt", amount);
            on.onClick = [this] { if (onSelect) onSelect (fx); repaint(); };
            amount.onDragStart = [this] { if (onSelect) onSelect (fx); };
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, getLocalBounds().reduced (2));
            if (on.getToggleState() || selected)
            {
                juce::Path p; p.addRoundedRectangle (getLocalBounds().toFloat().reduced (3.0f), 9.0f);
                glow (g, p, selected ? col::cyan : col::purple, 1.2f);
            }
            g.setColour (col::text);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            auto title = U (fxInfo (fx).name).upToFirstOccurrenceOf (" (", false, false);
            g.drawFittedText (title, getLocalBounds().reduced (6).removeFromTop (18), juce::Justification::centred, 1);
        }
        void mouseDown (const juce::MouseEvent&) override { if (onSelect) onSelect (fx); }
        void resized() override
        {
            auto r = getLocalBounds().reduced (6).withTrimmedTop (18);
            on.setBounds (r.removeFromBottom (22).withSizeKeepingCentre (52, 22));
            amount.setBounds (r);
        }
    };

    struct FxPage : public Page, private juce::Timer
    {
        FxPage (Processor& p) : Page (p), curve (p)
        {
            for (int i = 0; i < numFx; ++i)
            {
                auto* c = cards.add (new FxCard (p, i));
                c->onSelect = [this] (int f) { select (f); };
                addAndMakeVisible (c);
            }
            for (auto* k : { &k0, &k1, &k2, &k3 }) addAndMakeVisible (k);
            addAndMakeVisible (curve);
            addAndMakeVisible (preset);
            addAndMakeVisible (sync);
            buttons.add (*this, "Apagar todos", [this] { for (int i = 0; i < numFx; ++i) proc.setValue ("fx" + juce::String (i) + "_on", 0); });
            preset.onPick = [this] (int i)
            {
                const auto& pr = fxInfo (current).presets[(size_t) juce::jlimit (0, 2, i)];
                const juce::String id = "fx" + juce::String (current) + "_";
                proc.setValue (id + "on", 1); proc.setValue (id + "amt", pr.amount);
                proc.setValue (id + "p1", pr.p1); proc.setValue (id + "p2", pr.p2); proc.setValue (id + "p3", pr.p3);
                proc.setValue (id + "sync", (float) pr.sync);
                sync.box.setSelectedItemIndex (pr.sync, juce::dontSendNotification);
            };
            sync.onPick = [this] (int i) { proc.setValue ("fx" + juce::String (current) + "_sync", (float) i); };
            select (0);
            startTimerHz (20);
        }
        void select (int fx)
        {
            current = curve.fx = fx;
            const auto& info = fxInfo (fx);
            const juce::String id = "fx" + juce::String (fx) + "_";
            k0.bind (proc, id + "amt", "Intensidad");
            k1.bind (proc, id + "p1", U (info.p1));
            k2.bind (proc, id + "p2", U (info.p2));
            k3.bind (proc, id + "p3", U (info.p3));
            juce::StringArray names;
            for (auto& pr : info.presets) names.add (U (pr.name));
            preset.set ("Preset del efecto", names, -1);
            preset.box.setTextWhenNothingSelected (U ("Elegir…"));
            sync.set (info.usesSync ? U ("Sincronización BPM (negra = 1/4)") : U ("Sincronización (no aplica)"), syncNames(), (int) proc.value (id + "sync"));
            sync.box.setEnabled (info.usesSync);
            for (auto* c : cards) { c->selected = c->fx == fx; c->repaint(); }
            repaint();
        }
        void refresh() override { select (current); }
        void timerCallback() override { if (isShowing()) curve.repaint(); }
        void paint (juce::Graphics& g) override { drawPanel (g, detail, U (fxInfo (current).name)); }
        void resized() override
        {
            auto r = getLocalBounds();
            detail = r.removeFromRight (360);
            r.removeFromRight (8);
            const int w = r.getWidth() / 5, h = r.getHeight() / 4;
            for (int i = 0; i < cards.size(); ++i) cards[i]->setBounds (r.getX() + (i % 5) * w, r.getY() + (i / 5) * h, w, h);
            buttons.list[0]->setBounds (r.getX() + 4 * w + 8, r.getY() + 3 * h + h / 2 - 18, w - 16, 36);
            auto d = detail.reduced (12).withTrimmedTop (22);
            curve.setBounds (d.removeFromTop (150));
            d.removeFromTop (8);
            auto top = d.removeFromTop (110);
            k0.setBounds (top.removeFromLeft (top.getWidth() / 2));
            k1.setBounds (top);
            auto second = d.removeFromTop (110);
            k2.setBounds (second.removeFromLeft (second.getWidth() / 2));
            k3.setBounds (second);
            d.removeFromTop (8);
            preset.setBounds (d.removeFromTop (46));
            sync.setBounds (d.removeFromTop (46));
        }
        int current = 0;
        juce::OwnedArray<FxCard> cards;
        FxCurveView curve;
        Knob k0, k1, k2, k3;
        Choice preset, sync;
        Buttons buttons;
        juce::Rectangle<int> detail;
    };

    //==========================================================================
    struct PresetsPage : public Page
    {
        struct Model : public juce::ListBoxModel
        {
            juce::StringArray items; std::function<void (int)> click, doubleClick;
            int getNumRows() override { return items.size(); }
            void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
            {
                if (sel) g.fillAll (col::violet.withAlpha (0.55f));
                g.setColour (col::text);
                g.setFont (15.0f);
                g.drawText (items[row], 12, 0, w - 12, h, juce::Justification::centredLeft);
            }
            void listBoxItemClicked (int row, const juce::MouseEvent&) override { if (click) click (row); }
            void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override { if (doubleClick) doubleClick (row); }
        };

        PresetsPage (Processor& p) : Page (p)
        {
            categories.items = styleNames();
            categories.items.add ("Mis presets");
            categories.click = [this] (int row) { category = row; fill(); };
            presets.doubleClick = [this] (int) { load(); };
            catList.setModel (&categories); catList.setRowHeight (28);
            list.setModel (&presets); list.setRowHeight (34);
            addAndMakeVisible (catList); addAndMakeVisible (list);
            name.setTextToShowWhenEmpty (U ("Nombre de tu preset"), col::dim);
            addAndMakeVisible (name);
            buttons.add (*this, "Cargar preset", [this] { load(); });
            buttons.add (*this, "Guardar actual", [this] { saveUser(); });
            buttons.add (*this, "Borrar (solo propios)", [this] { removeUser(); });
            catList.selectRow (0);
            fill();
        }
        void fill()
        {
            presets.items.clear(); factory.clear(); files.clear();
            if (category >= styleNames().size())
                for (auto& f : userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.rmpreset"))
                { files.add (f); presets.items.add (f.getFileNameWithoutExtension()); }
            else
                for (auto& pr : factoryPresets())
                    if (pr.category == category)
                    { factory.push_back (&pr); presets.items.add (U (pr.name) + "   -   " + juce::String ((int) pr.bpm) + " BPM, " + instrumentNames()[pr.instrument]); }
            list.deselectAllRows();
            list.updateContent();
            list.repaint();
        }
        void load()
        {
            const int i = list.getSelectedRow();
            if (i < 0) return;
            if (category < styleNames().size()) proc.applyPreset (*factory[(size_t) i]);
            else if (! proc.loadProject (files[i])) alert ("No se pudo cargar el preset.");
        }
        void saveUser()
        {
            const auto n = juce::File::createLegalFileName (name.getText().trim());
            if (n.isEmpty()) { alert ("Escribe un nombre para el preset."); return; }
            if (! proc.saveUserPreset (userPresetFolder().getChildFile (n + ".rmpreset"))) { alert ("No se pudo guardar."); return; }
            category = styleNames().size();
            catList.selectRow (category);
            fill();
        }
        void removeUser()
        {
            const int i = list.getSelectedRow();
            if (category == styleNames().size() && i >= 0) { files[i].moveToTrash(); fill(); }
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, left, U ("Categorías"));
            drawPanel (g, right, U ("Presets (doble clic para cargar)"));
        }
        void resized() override
        {
            auto r = getLocalBounds();
            left = r.removeFromLeft (300);
            catList.setBounds (left.reduced (8).withTrimmedTop (22));
            r.removeFromLeft (8);
            right = r;
            auto a = right.reduced (10).withTrimmedTop (22);
            auto bottom = a.removeFromBottom (38);
            name.setBounds (bottom.removeFromLeft (300).reduced (2, 4));
            buttons.grid (bottom, 3, 38);
            list.setBounds (a.withTrimmedBottom (8));
        }
        Model categories, presets;
        juce::ListBox catList, list;
        juce::TextEditor name;
        Buttons buttons;
        int category = 0;
        std::vector<const Preset*> factory;
        juce::Array<juce::File> files;
        juce::Rectangle<int> left, right;
    };

    //==========================================================================
    struct Job : public juce::Thread
    {
        Job() : juce::Thread ("analisis") {}
        ~Job() override { stopThread (10000); }
        juce::AudioBuffer<float> audio; double rate = 44100; bool poly = false;
        std::function<void (AnalysisResult)> done;
        void run() override
        {
            auto result = analyzeAudio (audio, rate, poly, [this] { return threadShouldExit(); });
            if (threadShouldExit()) return;
            juce::MessageManager::callAsync ([cb = done, result] { if (cb) cb (result); });
        }
    };

    struct AnalyzerPage : public Page, public juce::FileDragAndDropTarget
    {
        AnalyzerPage (Processor& p, FileActions& f, std::function<void (int)> go) : Page (p), files (f), roll (p, notes, false)
        {
            formats.registerBasicFormats();
            buttons.add (*this, "Cargar audio", [this] { choose(); });
            analyzeButton = buttons.add (*this, "Analizar", [this] { analyze(); });
            buttons.add (*this, "Escuchar audio + FX", [this] { proc.play (true); });
            buttons.add (*this, "Detener", [this] { proc.stop(); });
            buttons.add (*this, "Enviar al editor", [this, go]
            {
                if (notes.get().notes.empty()) return;
                proc.clip.set (notes.get());
                if (result.bpm > 0) { proc.setValue ("bpm", (float) result.bpm); proc.gen.key = result.key; proc.gen.scale = result.scale; proc.sendChangeMessage(); }
                go (1);
            });
            buttons.add (*this, "Exportar MIDI", [this]
            {
                if (notes.get().notes.empty()) { alert ("Primero analiza un audio."); return; }
                files.chooser = std::make_unique<juce::FileChooser> ("Exportar MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("audio.mid"), "*.mid");
                files.chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
                {
                    const auto file = fc.getResult();
                    if (file != juce::File() && ! saveMidi (notes.get(), file.withFileExtension ("mid"), result.bpm > 0 ? result.bpm : proc.value ("bpm"), 0))
                        alert ("No se pudo escribir el MIDI.");
                });
            });
            buttons.add (*this, "Exportar WAV + FX", [this] { files.exportWav (true); });
            mode.set (U ("Modo de análisis"), { U ("Monofónico / melodía principal"), U ("Polifónico (aproximado)") }, 0);
            addAndMakeVisible (mode);
            addAndMakeVisible (roll);
        }
        ~AnalyzerPage() override { job.stopThread (10000); }
        bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1; }
        void filesDropped (const juce::StringArray& f, int, int) override { loadFile (juce::File (f[0])); }
        void choose()
        {
            files.chooser = std::make_unique<juce::FileChooser> ("Cargar audio", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                                 formats.getWildcardForAllFormats());
            files.chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                        [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) loadFile (fc.getResult()); });
        }
        void loadFile (const juce::File& file)
        {
            if (job.isThreadRunning()) return;
            std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
            if (reader == nullptr || reader->lengthInSamples < 1) { alert ("Formato no compatible: " + file.getFileName()); return; }
            const auto length = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 600)); // máx. 10 min
            juce::AudioBuffer<float> b ((int) juce::jmin (2u, reader->numChannels), length);
            reader->read (&b, 0, length, 0, true, true);
            proc.stop();
            fileName = file.getFileName();
            proc.setSourceAudio (std::move (b), reader->sampleRate);
            result = {};
            notes.set ({}, false);
            repaint();
        }
        void analyze()
        {
            if (job.isThreadRunning()) return;
            if (proc.sourceAudio().getNumSamples() == 0) { alert ("Primero carga un archivo de audio."); return; }
            job.audio.makeCopyOf (proc.sourceAudio());
            job.rate = proc.sourceRate();
            job.poly = mode.box.getSelectedItemIndex() == 1;
            analyzeButton->setButtonText ("Analizando...");
            analyzeButton->setEnabled (false);
            job.done = [safe = juce::Component::SafePointer<AnalyzerPage> (this)] (AnalysisResult r)
            {
                if (safe == nullptr) return;
                safe->result = r;
                safe->notes.set (r.clip, false);
                safe->roll.frameNotes();
                safe->analyzeButton->setButtonText ("Analizar");
                safe->analyzeButton->setEnabled (true);
                safe->repaint();
            };
            job.startThread();
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, wave, fileName.isEmpty() ? U ("Arrastra aquí un WAV, MP3, AIFF, FLAC u OGG") : "Audio: " + fileName);
            const auto& a = proc.sourceAudio();
            auto r = wave.reduced (12).withTrimmedTop (18);
            if (a.getNumSamples() > 0)
            {
                const int per = juce::jmax (1, a.getNumSamples() / juce::jmax (1, r.getWidth()));
                for (int x = 0; x < r.getWidth() && x * per < a.getNumSamples(); ++x)
                {
                    const float m = a.getMagnitude (x * per, juce::jmin (per, a.getNumSamples() - x * per));
                    g.setColour (col::blue.interpolatedWith (col::purple, (float) x / (float) r.getWidth()));
                    g.fillRect ((float) (r.getX() + x), (float) r.getCentreY() - m * r.getHeight() * 0.5f, 1.0f, juce::jmax (1.0f, m * (float) r.getHeight()));
                }
            }
            drawPanel (g, info, "Resultados");
            auto t = info.reduced (12).withTrimmedTop (18);
            g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
            g.setColour (col::text);
            if (result.bpm <= 0 && result.clip.notes.empty()) { g.drawText (U ("Sin análisis todavía."), t, juce::Justification::topLeft); return; }
            g.drawText ("BPM: " + juce::String (result.bpm, 1), t.removeFromTop (22), juce::Justification::centredLeft);
            g.drawText (U ("Tonalidad: ") + noteNames()[result.key] + (result.scale == Scale::major ? " Mayor" : " Menor")
                        + "  (confianza " + juce::String (juce::roundToInt (result.keyConfidence * 100)) + " %)", t.removeFromTop (22), juce::Justification::centredLeft);
            g.drawText ("Notas detectadas: " + juce::String ((int) result.clip.notes.size()), t.removeFromTop (22), juce::Justification::centredLeft);
            g.setColour (col::cyan);
            g.drawFittedText (U ("Acordes por compás: ") + result.chords.joinIntoString ("  |  "), t, juce::Justification::topLeft, 4);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            auto bar = r.removeFromTop (46);
            mode.setBounds (bar.removeFromRight (250).reduced (4, 0));
            buttons.grid (bar.withTrimmedTop (6), 7, 36);
            auto top = r.removeFromTop (150);
            info = top.removeFromRight (400);
            wave = top.withTrimmedRight (8);
            r.removeFromTop (8);
            roll.setBounds (r);
        }
        FileActions& files;
        juce::AudioFormatManager formats;
        ClipModel notes;
        PianoRoll roll;
        Buttons buttons;
        Choice mode;
        juce::TextButton* analyzeButton = nullptr;
        AnalysisResult result;
        juce::String fileName;
        juce::Rectangle<int> wave, info;
        Job job;
    };

    //==========================================================================
    struct SettingsPage : public Page
    {
        SettingsPage (Processor& p) : Page (p)
        {
            master.bind (p, "master", "Volumen (dB)", false);
            attack.bind (p, "attack", "Ataque");
            release.bind (p, "release", "Release");
            cutoff.bind (p, "cutoff", "Brillo");
            for (auto* k : { &master, &attack, &release, &cutoff }) addAndMakeVisible (k);
            hostSync.setButtonText (U ("Plugin: seguir el tempo y el transporte del DAW"));
            midiOut.setButtonText (U ("Enviar las notas por la salida MIDI (para tocar otros instrumentos)"));
            addAndMakeVisible (hostSync); addAndMakeVisible (midiOut);
            a1 = std::make_unique<ButtonAttach> (p.params, "hostSync", hostSync);
            a2 = std::make_unique<ButtonAttach> (p.params, "midiOut", midiOut);
        }
        void paint (juce::Graphics& g) override
        {
            drawPanel (g, sound, "Sonido del instrumento interno");
            drawPanel (g, other, U ("Ajustes generales"));
            g.setColour (col::dim);
            g.setFont (14.0f);
            g.drawFittedText (U ("Aplicación independiente: el dispositivo de audio y MIDI se elige con el botón Options de la barra de la ventana.\n"
                                 "Presets propios: ") + userPresetFolder().getFullPathName() + U ("\n"
                                 "Todas las funciones trabajan sin conexión a internet.\n\nReggaeton Melody Pro 0.1.0  ·  VM Music  ·  Creador: Vaker Flow"),
                              other.reduced (16).withTrimmedTop (90), juce::Justification::topLeft, 8);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            sound = r.removeFromTop (200);
            auto a = sound.reduced (16).withTrimmedTop (16);
            for (auto* k : { &master, &attack, &release, &cutoff }) k->setBounds (a.removeFromLeft (150));
            r.removeFromTop (8);
            other = r;
            auto o = other.reduced (16).withTrimmedTop (16);
            hostSync.setBounds (o.removeFromTop (30));
            midiOut.setBounds (o.removeFromTop (30));
        }
        Knob master, attack, release, cutoff;
        juce::ToggleButton hostSync, midiOut;
        std::unique_ptr<ButtonAttach> a1, a2;
        juce::Rectangle<int> sound, other;
    };
}

juce::File userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("VM Music").getChildFile ("Reggaeton Melody Pro").getChildFile ("Presets");
}

void FileActions::save (const juce::String& title, const juce::String& name, const juce::String& pattern, std::function<bool (juce::File)> fn)
{
    chooser = std::make_unique<juce::FileChooser> (title, juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (name), pattern);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
        [fn, ext = pattern.fromFirstOccurrenceOf (".", false, false)] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f != juce::File() && ! fn (f.withFileExtension (ext))) alert ("No se pudo guardar el archivo.");
        });
}
void FileActions::saveProject() { save ("Guardar proyecto", "proyecto.rmproj", "*.rmproj", [this] (juce::File f) { return proc.saveProject (f); }); }
void FileActions::exportMidi()  { save ("Exportar MIDI", "melodia.mid", "*.mid", [this] (juce::File f) { return proc.exportMidi (f); }); }
void FileActions::exportWav (bool src)
{
    if (src && proc.sourceAudio().getNumSamples() == 0) { alert ("Primero carga un archivo de audio."); return; }
    save ("Exportar WAV", "melodia.wav", "*.wav", [this, src] (juce::File f) { return proc.exportWav (f, src); });
}
void FileActions::openProject()
{
    chooser = std::make_unique<juce::FileChooser> ("Abrir proyecto", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.rmproj");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult().existsAsFile() && ! proc.loadProject (fc.getResult())) alert (U ("El archivo no es un proyecto válido."));
    });
}
void FileActions::importMidi()
{
    chooser = std::make_unique<juce::FileChooser> ("Importar MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.mid;*.midi");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        if (! fc.getResult().existsAsFile()) return;
        Clip c;
        if (loadMidi (fc.getResult(), c, proc.gen.beatsPerBar())) { proc.clip.set (c); proc.sendChangeMessage(); }
        else alert ("No se encontraron notas en el archivo.");
    });
}

std::unique_ptr<Page> makeHomePage (Processor& p, FileActions& f, std::function<void (int)> go) { return std::make_unique<HomePage> (p, f, go); }
std::unique_ptr<Page> makeToolsPage (Processor& p, FileActions& f) { return std::make_unique<ToolsPage> (p, f); }
std::unique_ptr<Page> makeUrbanPage (Processor& p) { return std::make_unique<UrbanPage> (p); }
std::unique_ptr<Page> makeFxPage (Processor& p) { return std::make_unique<FxPage> (p); }
std::unique_ptr<Page> makePresetsPage (Processor& p) { return std::make_unique<PresetsPage> (p); }
std::unique_ptr<Page> makeAnalyzerPage (Processor& p, FileActions& f, std::function<void (int)> go) { return std::make_unique<AnalyzerPage> (p, f, go); }
std::unique_ptr<Page> makeSettingsPage (Processor& p) { return std::make_unique<SettingsPage> (p); }
}
