#pragma once
#include "PluginProcessor.h"

class ModernLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ModernLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class ResponseCurve : public juce::Component, private juce::Timer
{
public:
    explicit ResponseCurve (ResonanzAudioProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int selected = -1;
private:
    void timerCallback() override { repaint(); }
    float xForFreq (float f) const;
    float freqForX (float x) const;
    float yForDb (float db) const;
    float dbForY (float y) const;
    void setParam (const juce::String& id, float v);
    ResonanzAudioProcessor& proc;
};

class ResonanzAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzAudioProcessorEditor (ResonanzAudioProcessor&);
    ~ResonanzAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (meterArea); }
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    juce::Slider* knob (const juce::String& id, const juce::String& label);

    ResonanzAudioProcessor& proc;
    ModernLookAndFeel lnf;
    ResponseCurve curve;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::OwnedArray<juce::ComboBox> combos;
    std::vector<std::unique_ptr<SA>> sAtt;
    std::vector<std::unique_ptr<BA>> bAtt;
    std::vector<std::unique_ptr<CA>> cAtt;
    juce::ComboBox presetBox;
    juce::Rectangle<int> meterArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzAudioProcessorEditor)
};
