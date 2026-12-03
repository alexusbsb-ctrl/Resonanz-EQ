#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SpringView.h"
#include "Theme.h"

class BandCard : public juce::Component
{
public:
    BandCard (PhysEQAudioProcessor& p, int index)
        : idx (index), colour (Theme::bandColour (index)), spring (Theme::bandColour (index))
    {
        addAndMakeVisible (spring);
        initKnob (freq);
        initKnob (gain);
        initKnob (q);

        on.setColour (juce::ToggleButton::tickColourId, colour);
        addAndMakeVisible (on);

        freqAtt = std::make_unique<SliderAtt> (p.apvts, Params::id ("freq", idx), freq);
        gainAtt = std::make_unique<SliderAtt> (p.apvts, Params::id ("gain", idx), gain);
        qAtt    = std::make_unique<SliderAtt> (p.apvts, Params::id ("q", idx), q);
        onAtt   = std::make_unique<ButtonAtt> (p.apvts, Params::id ("on", idx), on);

        onP   = p.apvts.getRawParameterValue (Params::id ("on", idx));
        freqP = p.apvts.getRawParameterValue (Params::id ("freq", idx));
        qP    = p.apvts.getRawParameterValue (Params::id ("q", idx));
    }

    void tick (float motion)
    {
        const bool isOn = onP->load() > 0.5f;
        if (isOn != lastOn)
        {
            lastOn = isOn;
            setAlpha (isOn ? 1.0f : 0.45f);
        }
        const float f = freqP->load();
        const float fn = juce::jlimit (0.0f, 1.0f, std::log (f / 20.0f) / std::log (1000.0f));
        spring.tick (isOn ? motion : 0.0f, fn, qP->load());
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.fillRoundedRectangle (r, 12.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);

        g.setColour (colour);
        g.fillEllipse (14.0f, 15.0f, 7.0f, 7.0f);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText ("BAND " + juce::String (idx + 1), 26, 10, 70, 16, juce::Justification::centredLeft, false);

        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        const char* caps[3] = { "FREQ", "GAIN", "Q" };
        for (int i = 0; i < 3; ++i)
            g.drawText (caps[i], captionRects[i], juce::Justification::centred, false);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (8);
        auto header = r.removeFromTop (20);
        on.setBounds (header.removeFromRight (34));
        r.removeFromTop (2);
        spring.setBounds (r.removeFromTop (96));
        auto caps = r.removeFromTop (16);
        const int w = r.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
            captionRects[i] = caps.withX (r.getX() + i * w).withWidth (w);
        freq.setBounds (r.removeFromLeft (w));
        gain.setBounds (r.removeFromLeft (w));
        q.setBounds (r);
    }

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void initKnob (juce::Slider& s)
    {
        using namespace juce;
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 46, 14);
        s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        s.setColour (Slider::rotarySliderFillColourId, colour);
        s.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        s.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        s.setColour (Slider::textBoxHighlightColourId, colour.withAlpha (0.3f));
        addAndMakeVisible (s);
    }

    int idx;
    juce::Colour colour;
    SpringView spring;
    juce::Slider freq, gain, q;
    juce::ToggleButton on;
    juce::Rectangle<int> captionRects[3];
    bool lastOn = true;
    std::atomic<float>* onP = nullptr;
    std::atomic<float>* freqP = nullptr;
    std::atomic<float>* qP = nullptr;

    std::unique_ptr<SliderAtt> freqAtt, gainAtt, qAtt;
    std::unique_ptr<ButtonAtt> onAtt;
};
