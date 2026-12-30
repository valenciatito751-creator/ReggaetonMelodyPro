#pragma once
#include "PianoRoll.h"

namespace rmp
{
struct Page : public juce::Component
{
    explicit Page (Processor& p) : proc (p) {}
    virtual void refresh() {}   // tras cambios de proyecto, preset o generación
    Processor& proc;
};
// Acciones de archivo compartidas entre páginas.
struct FileActions
{
    explicit FileActions (Processor& p) : proc (p) {}
    void openProject();
    void saveProject();
    void exportMidi();
    void exportWav (bool sourceAudio);
    void importMidi();
    Processor& proc;
    std::unique_ptr<juce::FileChooser> chooser;
private:
    void save (const juce::String& title, const juce::String& name, const juce::String& pattern, std::function<bool (juce::File)>);
};

std::unique_ptr<Page> makeHomePage (Processor&, FileActions&, std::function<void (int)> goToTab);
std::unique_ptr<Page> makeToolsPage (Processor&, FileActions&);
std::unique_ptr<Page> makeUrbanPage (Processor&);
std::unique_ptr<Page> makeFxPage (Processor&);
std::unique_ptr<Page> makePresetsPage (Processor&);
std::unique_ptr<Page> makeAnalyzerPage (Processor&, FileActions&, std::function<void (int)> goToTab);
std::unique_ptr<Page> makeSettingsPage (Processor&);
juce::File userPresetFolder();
}
