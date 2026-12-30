#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Core/Music.h"

namespace rmp
{
namespace col
{
    const juce::Colour bg { 0xff05060f }, panel { 0xff0c1024 }, panel2 { 0xff121834 }, line { 0xff27306a },
        blue { 0xff2f8bff }, violet { 0xff8a4dff }, purple { 0xffc04dff }, cyan { 0xff37e6ff },
        text { 0xffe8ecff }, dim { 0xff8d97c4 };
}
inline void glow (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w = 2.0f)
{
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (c.withAlpha (0.08f * (float) (4 - i)));
        g.strokePath (p, juce::PathStrokeType (w + (float) i * 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (c);
    g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
inline void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title = {})
{
    const auto f = r.toFloat();
    g.setGradientFill ({ col::panel2, f.getX(), f.getY(), col::panel, f.getX(), f.getBottom(), false });
    g.fillRoundedRectangle (f, 10.0f);
    g.setColour (col::line);
    g.drawRoundedRectangle (f.reduced (0.5f), 10.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (col::cyan);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (title.toUpperCase().replaceCharacters (U ("áéíóúñ"), U ("ÁÉÍÓÚÑ")), r.reduced (12, 6).removeFromTop (18), juce::Justification::centredLeft);
    }
}

class NeonLook : public juce::LookAndFeel_V4
{
public:
    NeonLook()
    {
        setColour (juce::ResizableWindow::backgroundColourId, col::bg);
        setColour (juce::Label::textColourId, col::text);
        setColour (juce::TextButton::buttonColourId, col::panel2);
        setColour (juce::TextButton::buttonOnColourId, col::violet);
        setColour (juce::TextButton::textColourOffId, col::text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ComboBox::backgroundColourId, col::panel);
        setColour (juce::ComboBox::outlineColourId, col::line);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::ComboBox::arrowColourId, col::cyan);
        setColour (juce::PopupMenu::backgroundColourId, col::panel2);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::violet);
        setColour (juce::Slider::textBoxTextColourId, col::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::thumbColourId, col::purple);
        setColour (juce::Slider::trackColourId, col::violet);
        setColour (juce::Slider::backgroundColourId, col::line);
        setColour (juce::ListBox::backgroundColourId, col::panel);
        setColour (juce::ListBox::textColourId, col::text);
        setColour (juce::TextEditor::backgroundColourId, col::panel);
        setColour (juce::TextEditor::textColourId, col::text);
        setColour (juce::ToggleButton::textColourId, col::text);
        setColour (juce::ToggleButton::tickColourId, col::cyan);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (5.0f);
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        const float angle = a0 + pos * (a1 - a0);
        juce::Path track, value;
        track.addCentredArc (c.x, c.y, r, r, 0, a0, a1, true);
        value.addCentredArc (c.x, c.y, r, r, 0, a0, angle, true);
        g.setColour (col::line);
        g.strokePath (track, juce::PathStrokeType (3.0f));
        glow (g, value, col::blue.interpolatedWith (col::purple, pos).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.3f), 3.0f);
        const float k = r * 0.72f;
        g.setGradientFill ({ juce::Colour (0xff2a3260), c.x, c.y - k, juce::Colour (0xff070914), c.x, c.y + k, false });
        g.fillEllipse (c.x - k, c.y - k, k * 2, k * 2);
        g.setColour (col::line);
        g.drawEllipse (c.x - k, c.y - k, k * 2, k * 2, 1.0f);
        g.setColour (col::cyan);
        g.drawLine ({ c.getPointOnCircumference (k * 0.45f, angle), c.getPointOnCircumference (k * 0.92f, angle) }, 2.5f);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        const bool on = b.getToggleState();
        g.setGradientFill ({ (on ? col::violet : base).brighter (down ? 0.3f : over ? 0.15f : 0.0f), r.getX(), r.getY(),
                             on ? col::blue.darker (0.4f) : base.darker (0.5f), r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 6.0f);
        juce::Path p; p.addRoundedRectangle (r, 6.0f);
        if (on || over) glow (g, p, on ? col::purple : col::blue, 1.2f);
        else { g.setColour (col::line.brighter (0.2f)); g.strokePath (p, juce::PathStrokeType (1.0f)); }
    }
};
}
