#include "PluginEditor.h"

namespace
{
    const juce::Colour bg { 12, 17, 27 };
    const juce::Colour panel { 22, 30, 44 };
    const juce::Colour accent { 54, 214, 190 };
    const juce::Colour text { 232, 240, 248 };
}

ResonanzEQAudioProcessorEditor::ResonanzEQAudioProcessorEditor(ResonanzEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 560);
    const juce::String ids[] = { "lowFreq", "lowGain", "lowMidFreq", "lowMidGain", "lowMidQ",
        "highMidFreq", "highMidGain", "highMidQ", "highFreq", "highGain", "peakFreq",
        "peakGain", "peakQ", "lowCut", "highCut", "output" };
    const juce::String names[] = { "LOW FREQ", "LOW GAIN", "LOW-MID FREQ", "LOW-MID GAIN", "LOW-MID Q",
        "HIGH-MID FREQ", "HIGH-MID GAIN", "HIGH-MID Q", "HIGH FREQ", "HIGH GAIN", "RESONANCE FREQ",
        "RESONANCE GAIN", "RESONANCE Q", "LOW CUT", "HIGH CUT", "OUTPUT" };
    for (int i = 0; i < 16; ++i) addControl(ids[i], names[i], i);

    modelBox.addItem("PASSIVE TUBE", 1);
    modelBox.addItem("INDUCTOR", 2);
    modelBox.addItem("L-C RESONANT", 3);
    modelBox.setColour(juce::ComboBox::backgroundColourId, panel);
    modelBox.setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(modelBox);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "model", modelBox);
}

void ResonanzEQAudioProcessorEditor::addControl(const juce::String& id, const juce::String& labelText, int)
{
    auto* s = sliders.add(new juce::Slider());
    s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
    s->setColour(juce::Slider::rotarySliderFillColourId, accent);
    s->setColour(juce::Slider::thumbColourId, text);
    s->setColour(juce::Slider::textBoxTextColourId, text);
    s->setColour(juce::Slider::textBoxBackgroundColourId, panel);
    addAndMakeVisible(s);
    auto* l = labels.add(new juce::Label());
    l->setText(labelText, juce::dontSendNotification);
    l->setJustificationType(juce::Justification::centred);
    l->setColour(juce::Label::textColourId, text.withAlpha(0.8f));
    l->setFont(juce::Font(10.5f, juce::Font::bold));
    addAndMakeVisible(l);
    attachments.add(new juce::AudioProcessorValueTreeState::SliderAttachment(processor.parameters, id, *s));
}

void ResonanzEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setColour(accent);
    g.fillRoundedRectangle(24.0f, 22.0f, 4.0f, 44.0f, 2.0f);
    g.setColour(text);
    g.setFont(juce::Font(29.0f, juce::Font::bold));
    g.drawText("RESONANZ EQ", 42, 20, 300, 36, juce::Justification::left);
    g.setColour(accent.withAlpha(0.8f));
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText("PHYSICAL MODELING • RESONANT TONE SHAPING", 44, 55, 420, 18, juce::Justification::left);
    g.setColour(panel);
    g.fillRoundedRectangle(24.0f, 92.0f, 852.0f, 390.0f, 14.0f);
    g.setColour(text.withAlpha(0.55f));
    g.setFont(11.0f);
    g.drawText("CIRCUIT CHARACTER", 42, 100, 170, 18, juce::Justification::left);
    g.drawText("TONE STAGES", 42, 224, 170, 18, juce::Justification::left);
}

void ResonanzEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto top = area.removeFromTop(88);
    juce::ignoreUnused(top);
    auto content = juce::Rectangle<int>(36, 128, 828, 340);
    modelBox.setBounds(650, 28, 220, 30);

    const int cols = 8;
    const int cellW = 102;
    const int cellH = 150;
    for (int i = 0; i < sliders.size(); ++i)
    {
        const int row = i / cols;
        const int col = i % cols;
        const int x = content.getX() + col * cellW;
        const int y = content.getY() + row * cellH + (row == 0 ? 38 : 0);
        labels[i]->setBounds(x, y, 98, 20);
        sliders[i]->setBounds(x + 4, y + 22, 90, 112);
    }
}
