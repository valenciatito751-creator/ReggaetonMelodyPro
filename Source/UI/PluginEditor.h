#pragma once
#include "Pages.h"

namespace rmp
{
class Editor : public juce::AudioProcessorEditor, private juce::ChangeListener, private juce::Timer, public juce::DragAndDropContainer
{
public:
    static constexpr int baseW = 1280, baseH = 820;
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showTab (int);

private:
    struct Body;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    Processor& proc;
    NeonLook look;
    std::unique_ptr<Body> body;
};
}
