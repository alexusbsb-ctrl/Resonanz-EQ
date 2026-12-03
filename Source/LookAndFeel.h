#pragma once
#include <JuceHeader.h>
#include "Theme.h"

class ModernLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ModernLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        using namespace juce;
        auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
        const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const auto col = s.findColour (Slider::rotarySliderFillColourId);
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float arcR = r - 2.0f;

        Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (col.withAlpha (0.25f));
        g.strokePath (val, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col);
        g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

        const float kr = r - 7.0f;
        g.setGradientFill (ColourGradient (Colour (0xff2e3350), c.x, c.y - kr, Colour (0xff141629), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

        const auto p1 = c.getPointOnCircumference (kr * 0.30f, angle);
        const auto p2 = c.getPointOnCircumference (kr * 0.90f, angle);
        g.setColour (Colours::white);
        g.drawLine (Line<float> (p1, p2), 2.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().withSizeKeepingCentre (30.0f, 14.0f);
        const bool on = b.getToggleState();
        const auto col = b.findColour (ToggleButton::tickColourId);
        g.setColour (on ? col.withAlpha (0.85f) : Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (r, 7.0f);
        const float d = 10.0f;
        const float cx = on ? r.getRight() - d - 2.0f : r.getX() + 2.0f;
        g.setColour (on ? Colours::white : Colours::white.withAlpha (0.55f));
        g.fillEllipse (cx, r.getCentreY() - d * 0.5f, d, d);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override
    {
        using namespace juce;
        const float cy = (float) y + (float) h * 0.5f;
        const float fx = (float) x, fw = (float) w;
        g.setColour (Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (fx, cy - 2.0f, fw, 4.0f, 2.0f);
        g.setGradientFill (ColourGradient (Theme::cyan(), fx, 0.0f, Theme::magenta(), fx + fw, 0.0f, false));
        g.fillRoundedRectangle (fx, cy - 2.0f, jmax (0.0f, sliderPos - fx), 4.0f, 2.0f);
        g.setColour (Theme::cyan().withAlpha (0.25f));
        g.fillEllipse (sliderPos - 9.0f, cy - 9.0f, 18.0f, 18.0f);
        g.setColour (Colours::white);
        g.fillEllipse (sliderPos - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    }
};
