#include "PluginEditor.h"

PhysEQAudioProcessorEditor::PhysEQAudioProcessorEditor (PhysEQAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), graph (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (graph);

    for (int b = 0; b < Params::kNumBands; ++b)
    {
        cards[(size_t) b] = std::make_unique<BandCard> (p, b);
        addAndMakeVisible (*cards[(size_t) b]);
    }

    outSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    outSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 74, 20);
    outSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    outSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (outSlider);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, "out", outSlider);

    setResizable (false, false);
    setSize (960, 620);
    startTimerHz (30);
}

PhysEQAudioProcessorEditor::~PhysEQAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PhysEQAudioProcessorEditor::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto bounds = getLocalBounds();
    g.setGradientFill (ColourGradient (Colour (0xff090b16), 0.0f, 0.0f, Colour (0xff1a1233), (float) getWidth(), (float) getHeight(), false));
    g.fillAll();

    g.setGradientFill (ColourGradient (Colour (0x3328d7ff), 120.0f, 40.0f, Colour (0x0028d7ff), 120.0f + 520.0f, 40.0f, true));
    g.fillRect (bounds);
    g.setGradientFill (ColourGradient (Colour (0x30e75bff), (float) getWidth() - 100.0f, (float) getHeight(), Colour (0x00e75bff), (float) getWidth() - 100.0f - 560.0f, (float) getHeight(), true));
    g.fillRect (bounds);

    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (26.0f, Font::bold)));
    g.drawText ("PhysEQ", 22, 6, 200, 30, Justification::centredLeft, false);
    g.setColour (Colours::white.withAlpha (0.45f));
    g.setFont (Font (FontOptions (10.5f)));
    g.drawText ("PHYSICAL-MODELING EQUALIZER  /  MASS - SPRING - DAMPER", 24, 34, 400, 14, Justification::centredLeft, false);

    g.setColour (Colours::white.withAlpha (0.45f));
    g.drawText ("OUTPUT", outSlider.getX() - 56, outSlider.getY(), 52, outSlider.getHeight(), Justification::centredRight, false);
}

void PhysEQAudioProcessorEditor::resized()
{
    graph.setBounds (20, 58, 920, 312);
    outSlider.setBounds (getWidth() - 20 - 240, 12, 240, 28);

    const int cardW = 148, gap = 6, y = 384, h = 214;
    for (int b = 0; b < Params::kNumBands; ++b)
        cards[(size_t) b]->setBounds (21 + b * (cardW + gap), y, cardW, h);
}

void PhysEQAudioProcessorEditor::timerCallback()
{
    graph.tick();
    for (int b = 0; b < Params::kNumBands; ++b)
        cards[(size_t) b]->tick (proc.bandMotion[b].load());
}
