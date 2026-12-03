#include "PluginEditor.h"
namespace {
const juce::Colour bg{12,17,27}, panel{22,30,44}, accent{54,214,190}, fg{232,240,248};
}
ResonanzEQAudioProcessorEditor::ResonanzEQAudioProcessorEditor(ResonanzEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(900,560);
    const juce::String ids[]={"lowFreq","lowGain","lowMidFreq","lowMidGain","lowMidQ",
        "highMidFreq","highMidGain","highMidQ","highFreq","highGain","peakFreq","peakGain",
        "peakQ","lowCut","highCut","output"};
    const juce::String names[]={"LOW FREQ","LOW GAIN","LOW-MID FREQ","LOW-MID GAIN","LOW-MID Q",
        "HIGH-MID FREQ","HIGH-MID GAIN","HIGH-MID Q","HIGH FREQ","HIGH GAIN","RESONANCE FREQ",
        "RESONANCE GAIN","RESONANCE Q","LOW CUT","HIGH CUT","OUTPUT"};
    for(int i=0;i<16;++i) addControl(ids[i],names[i]);
    modelBox.addItem("PASSIVE TUBE",1); modelBox.addItem("INDUCTOR",2); modelBox.addItem("L-C RESONANT",3);
    modelBox.setColour(juce::ComboBox::backgroundColourId,panel);
    modelBox.setColour(juce::ComboBox::textColourId,fg);
    addAndMakeVisible(modelBox);
    modelAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.parameters,"model",modelBox);
}
void ResonanzEQAudioProcessorEditor::addControl(const juce::String& id,const juce::String& name) {
    auto* s=sliders.add(new juce::Slider());
    s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s->setTextBoxStyle(juce::Slider::TextBoxBelow,false,76,20);
    s->setColour(juce::Slider::rotarySliderFillColourId,accent);
    s->setColour(juce::Slider::thumbColourId,fg);
    s->setColour(juce::Slider::textBoxTextColourId,fg);
    s->setColour(juce::Slider::textBoxBackgroundColourId,panel);
    addAndMakeVisible(s);
    auto* l=labels.add(new juce::Label());
    l->setText(name,juce::dontSendNotification);
    l->setJustificationType(juce::Justification::centred);
    l->setColour(juce::Label::textColourId,fg.withAlpha(0.8f));
    l->setFont(juce::Font(10.5f,juce::Font::bold));
    addAndMakeVisible(l);
    attachments.add(new juce::AudioProcessorValueTreeState::SliderAttachment(processor.parameters,id,*s));
}
void ResonanzEQAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(bg); g.setColour(accent); g.fillRoundedRectangle(24.0f,22.0f,4.0f,44.0f,2.0f);
    g.setColour(fg); g.setFont(juce::Font(29.0f,juce::Font::bold));
    g.drawText("RESONANZ EQ",42,20,300,36,juce::Justification::left);
    g.setColour(accent.withAlpha(0.8f)); g.setFont(juce::Font(10.0f,juce::Font::bold));
    g.drawText("PHYSICAL MODELING  |  RESONANT TONE SHAPING",44,55,440,18,juce::Justification::left);
    g.setColour(panel); g.fillRoundedRectangle(24.0f,92.0f,852.0f,390.0f,14.0f);
    g.setColour(fg.withAlpha(0.55f)); g.setFont(11.0f);
    g.drawText("CIRCUIT CHARACTER",42,100,190,18,juce::Justification::left);
    g.drawText("TONE STAGES",42,224,170,18,juce::Justification::left);
}
void ResonanzEQAudioProcessorEditor::resized() {
    juce::Rectangle<int> area(36,128,828,340);
    modelBox.setBounds(42,145,210,30);
    constexpr int cols=8, cw=102, ch=150;
    for(int i=0;i<sliders.size();++i) {
        int row=i/cols, col=i%cols, x=area.getX()+col*cw, y=area.getY()+row*ch+(row==0?38:0);
        labels[i]->setBounds(x,y,98,20); sliders[i]->setBounds(x+4,y+22,90,112);
    }
}
